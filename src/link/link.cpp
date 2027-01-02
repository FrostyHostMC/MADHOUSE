/* MADHOUSE Link. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* A small program that runs beside MADHOUSE on the PS5. It gives a phone or PC a direct, encrypted WebRTC connection to this
 * console: MADHOUSE's own page through data channels, and the console's picture, sound and a controller. No account and no server
 * of ours: MADHOUSE hands the two first messages over, then the devices talk to each other.
 * It only listens on 127.0.0.1; everything that comes in passes MADHOUSE first or needs the key in the player's link.
 * Reading the picture and sound and the virtual controller are ProsperoSunshine's (Darkatek7, GPL-3.0), in ps/. */
#include <rtc/rtc.hpp>
#include <opus.h>
#include <arpa/inet.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <csignal>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <string>
#include <sys/socket.h>
#include <sys/time.h>
#include <thread>
#include <unistd.h>
#include <vector>
extern "C" {
#include "platform/ps5/capture.h"
#include "platform/ps5/pad.h"
#include "platform/ps5/user_service.h"
int sceUserServiceGetForegroundUser(int *);
}
#ifndef MOCK
extern "C" int timingsafe_bcmp(const void *a, const void *b, size_t n) { const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b; int r = 0; while (n--) r |= *x++ ^ *y++; return r != 0; }
#endif
#define LINK_VER "1"   /* far.h expects the same: raise both when this file changes */
#ifndef MH_PORT
#define MH_PORT 6660
#endif
#ifndef LK_PORT
#define LK_PORT 6659
#endif
#ifndef MOCK
extern "C" int klog_printf(const char *, ...);
#define LOG(...) klog_printf("[MADHOUSE link] " __VA_ARGS__)
#else
#define LOG(...) fprintf(stderr, "[link] " __VA_ARGS__)
#endif
using namespace std;
using clk = chrono::steady_clock;
static atomic<bool> running{true};
static const uint16_t UDP = 47660;      /* one fixed port, so the router can be asked to let it in */

static mutex ERR; static string last_err;
static void fail(const string &s) { lock_guard l(ERR); last_err = s; LOG("%s\n", s.c_str()); }
static string jesc(const string &s) { string o = "\""; char b[8]; for (unsigned char c : s) { if (c == '"' || c == '\\') { o += '\\'; o += c; } else if (c < 32) { snprintf(b, sizeof b, "\\u%04x", c); o += b; } else o += c; } return o + "\""; }

/* ---- plain HTTP, to MADHOUSE and to the router */
static int tcp(uint32_t ip, int port, int secs) {
  int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return -1; timeval tv{secs, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
#ifdef SO_NOSIGPIPE
  int one = 1; setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
  sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = ip; if (connect(s, (sockaddr *)&a, sizeof a)) { close(s); return -1; } return s;
}
static bool put(int s, const void *d, size_t n) { const char *p = (const char *)d; while (n) { ssize_t k = send(s, p, n, 0); if (k < 0 && errno == EINTR) continue; if (k <= 0) return false; p += k; n -= k; } return true; }
static bool put(int s, const string &d) { return put(s, d.data(), d.size()); }

/* ---- asking the router for the port (UPnP), so phone networks that hide a phone behind changing ports get through too */
static atomic<bool> mapped{false};
static string http_do(uint32_t ip, int port, const string &rq, string *mine) {
  int s = tcp(ip, port, 5); if (s < 0) return ""; sockaddr_in me{}; socklen_t l = sizeof me; if (mine && !getsockname(s, (sockaddr *)&me, &l)) { char b[20]; inet_ntop(AF_INET, &me.sin_addr, b, sizeof b); *mine = b; }
  string r; char b[4096]; if (put(s, rq)) for (ssize_t k; r.size() < 300000 && (k = recv(s, b, sizeof b, 0)) > 0;) r.append(b, k); close(s); return r;
}
static bool split(const string &u, uint32_t &ip, int &port, string &path) {
  char h[64] = "", p[512] = "/"; port = 80; if (sscanf(u.c_str(), "http://%63[^:/]:%d%511s", h, &port, p) < 2) { port = 80; if (sscanf(u.c_str(), "http://%63[^:/]%511s", h, p) < 1) return false; } in_addr a; if (inet_pton(AF_INET, h, &a) != 1) return false; ip = a.s_addr; path = p; return true;
}
static bool map_port() {
  int s = socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) return false; timeval tv{2, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(1900); inet_pton(AF_INET, getenv("LK_SSDP") ? getenv("LK_SSDP") : "239.255.255.250", &a.sin_addr);
  const char *q = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n"; bool ok = false; for (int i = 0; i < 2; i++) sendto(s, q, strlen(q), 0, (sockaddr *)&a, sizeof a);
  char b[2048]; for (int i = 0; i < 6 && !ok; i++) { sockaddr_in from{}; socklen_t fl = sizeof from; ssize_t k = recvfrom(s, b, sizeof b - 1, 0, (sockaddr *)&from, &fl); if (k <= 0) break; b[k] = 0; char *l = strcasestr(b, "\r\nLOCATION:"); if (!l) continue; l += 11; while (*l == ' ') l++; string u(l, strcspn(l, "\r\n")), path, me; uint32_t ip; int port; if (!split(u, ip, port, path) || ip != from.sin_addr.s_addr) continue;
    char h[80], ips[20]; inet_ntop(AF_INET, &ip, ips, sizeof ips); snprintf(h, sizeof h, "%s:%d", ips, port); string x = http_do(ip, port, "GET " + path + " HTTP/1.0\r\nHost: " + h + "\r\nConnection: close\r\n\r\n", &me);
    for (const char *ty : { "WANIPConnection:1", "WANIPConnection:2", "WANPPPConnection:1" }) { string sv = string("urn:schemas-upnp-org:service:") + ty; size_t t = x.find(sv); if (t == string::npos) continue; size_t c = x.find("<controlURL>", t), e = x.find("</controlURL>", t); if (c == string::npos || e == string::npos || e < c) continue; string cu = x.substr(c + 12, e - c - 12); uint32_t ip2 = ip; int p2 = port; string pa = cu; if (cu.rfind("http://", 0) == 0 && (!split(cu, ip2, p2, pa) || ip2 != ip)) continue; if (pa.empty() || pa[0] != '/') pa = "/" + pa;
      for (int lease : { 7200, 0 }) { char by[1200]; snprintf(by, sizeof by, "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:AddPortMapping xmlns:u=\"%s\"><NewRemoteHost></NewRemoteHost><NewExternalPort>%d</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>%d</NewInternalPort><NewInternalClient>%s</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>MADHOUSE</NewPortMappingDescription><NewLeaseDuration>%d</NewLeaseDuration></u:AddPortMapping></s:Body></s:Envelope>", sv.c_str(), UDP, UDP, me.c_str(), lease);
        string r = http_do(ip, p2, "POST " + pa + " HTTP/1.0\r\nHost: " + h + "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + sv + "#AddPortMapping\"\r\nContent-Length: " + to_string(strlen(by)) + "\r\nConnection: close\r\n\r\n" + by, nullptr); if (r.find(" 200 ") != string::npos && r.find(" 200 ") < 15) { ok = true; break; } }
      if (ok) break; } }
  close(s); LOG("router: %s\n", ok ? "port open" : "no answer or refused"); return ok;
}
static atomic<bool> far_on{false};
static void map_loop() { for (int n = 0; running; n++) { if (far_on) { mapped = map_port(); for (int i = 0; i < (mapped ? 3000 : 600) && running && far_on; i++) this_thread::sleep_for(1s); } else this_thread::sleep_for(500ms); } }

/* ---- connections */
static mutex STUN; static vector<string> stun;
static rtc::Configuration conf(bool away) {
  rtc::Configuration c; c.enableIceUdpMux = true; c.portRangeBegin = c.portRangeEnd = UDP; c.mtu = 1280; c.maxMessageSize = 262144; lock_guard l(STUN); if (away || stun.size()) for (auto &s : stun) try { c.iceServers.emplace_back("stun:" + s); } catch (...) {} return c;
}
/* the description once every way in is known, with the router's port added */
struct gather { mutex m; condition_variable cv; bool done = false; };
static string finished(shared_ptr<rtc::PeerConnection> pc, shared_ptr<gather> g) {
  { unique_lock l(g->m); g->cv.wait_for(l, 4s, [&] { return g->done; }); } auto d = pc->localDescription(); if (!d) return ""; string s = string(*d); if (!mapped) return s;
  size_t t = s.find(" typ srflx"); if (t == string::npos) return s; size_t b = s.rfind("\r\na=candidate:", t); if (b == string::npos) return s; char ip[64]; int port; if (sscanf(s.c_str() + b + 14, "%*s %*d %*s %*u %63s %d", ip, &port) != 2 || port == UDP) return s; size_t e = s.find("\r\n", t);
  return s.substr(0, e) + "\r\na=candidate:77 1 UDP 1600000000 " + ip + " " + to_string(UDP) + " typ srflx raddr 0.0.0.0 rport 0" + s.substr(e);
}
static void hook(shared_ptr<rtc::PeerConnection> pc, shared_ptr<gather> g) { pc->onGatheringStateChange([g](rtc::PeerConnection::GatheringState s) { if (s == rtc::PeerConnection::GatheringState::Complete) { { lock_guard l(g->m); g->done = true; } g->cv.notify_all(); } }); }

/* ---- MADHOUSE's page from far away: each request is one data channel */
struct pipe_ { mutex m; condition_variable cv; deque<rtc::message_variant> q; bool shut = false; };
static bool take(pipe_ &p, rtc::message_variant &v, int secs) { unique_lock l(p.m); if (!p.cv.wait_for(l, chrono::seconds(secs), [&] { return !p.q.empty() || p.shut || !running; }) || p.q.empty()) return false; v = std::move(p.q.front()); p.q.pop_front(); return true; }
static bool room(rtc::DataChannel &d, size_t most) { for (int i = 0; d.bufferedAmount() > most; i++) { if (!d.isOpen() || !running || i > 60000) return false; this_thread::sleep_for(2ms); } return d.isOpen(); }
static void one_request(shared_ptr<rtc::DataChannel> d, shared_ptr<pipe_> p) {
  rtc::message_variant v; int s = -1; try {
    if (!take(*p, v, 30) || !holds_alternative<string>(v)) { d->close(); return; }
    char m[8], t[8000]; double len = 0; int ours = 0; if (sscanf(get<string>(v).c_str(), "%7s %7999s %lf %d", m, t, &len, &ours) != 4 || t[0] != '/' || (strcmp(m, "GET") && strcmp(m, "POST")) || len < 0) { d->send("400 0 text/plain"); d->close(); return; }
    if ((s = tcp(htonl(INADDR_LOOPBACK), MH_PORT, 120)) < 0) { d->send("503 0 text/plain"); room(*d, 0); d->close(); return; }
    char h[8400]; snprintf(h, sizeof h, "%s %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nX-Far: 1\r\n%sContent-Length: %.0f\r\nConnection: close\r\n\r\n", m, t, MH_PORT, ours ? "X-Madhouse: 1\r\n" : "", len);
    bool ok = put(s, h, strlen(h)); double got = 0, told = 0; while (ok && got < len) { if (!take(*p, v, 90)) { close(s); d->close(); return; } if (!holds_alternative<rtc::binary>(v)) continue; auto &b = get<rtc::binary>(v); if (got + b.size() > len) break; ok = put(s, b.data(), b.size()); got += b.size(); if (got - told >= 524288 || got >= len) { told = got; char a[40]; snprintf(a, sizeof a, "a%.0f", got); d->send(a); } }
    string r; char b[32768]; ssize_t k; size_t e; while ((e = r.find("\r\n\r\n")) == string::npos && r.size() < 65536 && (k = recv(s, b, sizeof b, 0)) > 0) r.append(b, k); if (e == string::npos) { d->send("502 0 text/plain"); room(*d, 0); close(s); d->close(); return; }
    int code = 502; double cl = -1; char ty[120] = "application/octet-stream"; sscanf(r.c_str(), "HTTP/%*s %d", &code); string hd = r.substr(0, e + 2); if (const char *c = strcasestr(hd.c_str(), "\r\nContent-Length:")) cl = atof(c + 17); if (const char *c = strcasestr(hd.c_str(), "\r\nContent-Type:")) sscanf(c + 15, " %119[^\r\n]", ty);
    char o[200]; snprintf(o, sizeof o, "%d %.0f %s", code, cl, ty); d->send(o); double out = r.size() - e - 4; auto give = [&](const char *x, size_t n) { while (n) { size_t z = min<size_t>(n, 16384); if (!room(*d, 1 << 20)) return false; d->send((const byte *)x, z); x += z; n -= z; } return true; };
    if (give(r.data() + e + 4, r.size() - e - 4)) while ((cl < 0 || out < cl) && (k = recv(s, b, sizeof b, 0)) > 0) { out += k; if (!give(b, k)) break; }
    d->send("end"); room(*d, 0); this_thread::sleep_for(200ms); d->close();
  } catch (const exception &x) { LOG("request: %s\n", x.what()); } if (s >= 0) close(s);
}
static mutex PEERS; static vector<shared_ptr<rtc::PeerConnection>> peers;
static void sweep() { vector<shared_ptr<rtc::PeerConnection>> dead; { lock_guard l(PEERS); for (size_t i = 0; i < peers.size();) { auto s = peers[i]->state(); if (s == rtc::PeerConnection::State::Closed || s == rtc::PeerConnection::State::Failed) { dead.push_back(peers[i]); peers.erase(peers.begin() + i); } else i++; } } for (auto &p : dead) p->close(); }
static string page_offer(const string &sdp) {
  sweep(); { lock_guard l(PEERS); if (peers.size() >= 8) return ""; } auto pc = make_shared<rtc::PeerConnection>(conf(true)); auto g = make_shared<gather>(); hook(pc, g);
  auto hi = make_shared<shared_ptr<rtc::DataChannel>>(); pc->onDataChannel([hi](shared_ptr<rtc::DataChannel> d) { if (d->label() == "hi") { *hi = d; return; } auto p = make_shared<pipe_>(); weak_ptr<pipe_> w = p; d->onMessage([w](rtc::message_variant v) { if (auto p = w.lock()) { { lock_guard l(p->m); p->q.push_back(std::move(v)); } p->cv.notify_all(); } }); d->onClosed([w] { if (auto p = w.lock()) { { lock_guard l(p->m); p->shut = true; } p->cv.notify_all(); } }); thread(one_request, d, p).detach(); });
  { lock_guard l(PEERS); peers.push_back(pc); } pc->setRemoteDescription(rtc::Description(sdp, "offer")); return finished(pc, g);
}

/* ---- the console's picture, sound and a controller */
struct show { shared_ptr<rtc::PeerConnection> pc; shared_ptr<rtc::Track> v, a; shared_ptr<rtc::DataChannel> pad; shared_ptr<rtc::RtpPacketizationConfig> vc, ac; string id; atomic<bool> key{true}, stop{false}, live{false}; atomic<int> loss{-1}; atomic<unsigned> frames{0}, sound{0}; int res = 3, kb = 8000; mutex pm; ps_pad_state ps{0, 128, 128, 128, 128, 0, 0}; uint32_t seq = 0; ps_pad_touch tp[2]{}; int tn = 0; bool pnew = false; thread t, pt; clk::time_point born = clk::now(); };
static mutex SH; static shared_ptr<show> now_;
static uint32_t player() { int u = -1; if (!ps_user_service_ready() && !sceUserServiceGetForegroundUser(&u) && u > 0) return (uint32_t)u; return ps_pad_default_user(); }
static void pad_loop(shared_ptr<show> w) {
  while (!w->stop && !w->live) this_thread::sleep_for(20ms); if (w->stop) return; ps_pad *p = nullptr; int rc = ps_pad_open(player(), &p); if (rc) { fail("The controller couldn't be added (" + to_string(rc) + ")."); return; }
  int m0 = -1, m1 = -1; while (!w->stop) { ps_pad_state s; ps_pad_touch t[2]; int n; bool nw; { lock_guard l(w->pm); s = w->ps; n = w->tn; t[0] = w->tp[0]; t[1] = w->tp[1]; nw = w->pnew; w->pnew = false; } ps_pad_set_touch(p, n, t); if (nw) ps_pad_send(p, &s);
    ps_pad_output o{}; if (!ps_pad_read_output(p, &o) && (o.motors[0] != m0 || o.motors[1] != m1)) { m0 = o.motors[0]; m1 = o.motors[1]; char b[24]; snprintf(b, sizeof b, "v%d %d", m0, m1); try { if (w->pad && w->pad->isOpen()) w->pad->send(string(b)); } catch (...) {} } this_thread::sleep_for(4ms); }
  ps_pad_close(p);
}
static bool has_nal(const uint8_t *d, size_t n, int type) { for (size_t i = 0; i + 3 < n; i++) if (!d[i] && !d[i + 1] && d[i + 2] == 1) { int t = d[i + 3] & 31; if (t == type) return true; if (t == 1) return false; i += 2; } return false; }
static void show_loop(shared_ptr<show> w) {
  while (!w->stop && !w->live) { if (clk::now() - w->born > 40s) { w->stop = true; return; } this_thread::sleep_for(10ms); } if (w->stop) return;
  vector<uint8_t> buf(4 << 20), hd, all; ps_capture *c = nullptr; uint8_t desc[0x70]; OpusEncoder *oe = opus_encoder_create(48000, 2, OPUS_APPLICATION_RESTRICTED_LOWDELAY, nullptr); if (oe) { opus_encoder_ctl(oe, OPUS_SET_BITRATE(128000)); opus_encoder_ctl(oe, OPUS_SET_INBAND_FEC(1)); opus_encoder_ctl(oe, OPUS_SET_PACKET_LOSS_PERC(5)); }
  vector<uint8_t> pk(0xC000); vector<float> pcm; bool snd = false; auto snd_try = clk::now(); uint64_t samples = 0; bool acounting = false; auto t0 = clk::now(); auto last = t0, asked = t0 - 10s, rated = t0; int kb = w->kb, tries = 0; bool first = true;
  while (!w->stop) {
    if (!c) { ps_capture_set_video_mode(w->res, 1); ps_capture_set_codec(0); ps_capture_set_ten_bit(0); ps_capture_set_opening_bitrate(w->kb * 1000u, w->kb * 1120u); ps_capture_set_reopening(!first); int rc = first ? ps_capture_open_or_fall_back(&c) : ps_capture_open(&c);
      if (rc || !c) { c = nullptr; if (ps_capture_stuck()) { fail("The PS5's recording service is stuck. Restart the PS5 and try again."); break; } if (++tries > 40) { const char *st = nullptr; int f = ps_capture_last_failure(&st); char b[200]; snprintf(b, sizeof b, "The PS5 didn't give its picture (%s, %x). Close Remote Play, Share Play or a broadcast, and try again.", st ? st : "?", f); fail(b); break; } this_thread::sleep_for(500ms); continue; }
      first = false; tries = 0; kb = w->kb; last = clk::now(); int n = ps_capture_headers(c, buf.data(), buf.size()); hd.assign(buf.data(), buf.data() + (n > 0 ? n : 0)); w->key = true; snd = false; snd_try = clk::now(); { lock_guard l(ERR); last_err.clear(); } }
    auto t = clk::now(); if (w->key && t - asked > 400ms) { w->key = false; asked = t; ps_capture_request_keyframe(c); }
    int lo = w->loss.exchange(-1); if (lo >= 0 && t - rated > 1500ms) { int want = lo > 8 ? kb * 7 / 10 : lo > 3 ? kb * 9 / 10 : lo == 0 ? kb + w->kb / 20 : kb; want = max(1200, min(want, w->kb)); if (want != kb) { kb = want; ps_capture_set_bitrate(c, kb * 1000u, kb * 1100u); } rated = t; }
    bool idle = true; int n = ps_capture_read(c, buf.data(), buf.size(), desc);
    if (n < 0 || t - last > 3s) { ps_capture_close(c); c = nullptr; this_thread::sleep_for(150ms); continue; }
    if (n > 0) { idle = false; last = t; const uint8_t *d = buf.data(); size_t z = n; if (has_nal(d, z, 5) && !has_nal(d, z, 7) && hd.size()) { all = hd; all.insert(all.end(), d, d + z); d = all.data(); z = all.size(); }
      w->frames++; try { if (w->v->isOpen()) w->v->sendFrame(rtc::binary((const byte *)d, (const byte *)d + z), chrono::duration<double>(t - t0)); } catch (const exception &) {} }
    if (!snd && t >= snd_try) { snd = !ps_capture_audio_open_ex(c, 0, 0, 0, 2, 180, 0); snd_try = t + 1s; pcm.clear(); }
    if (snd) { uint8_t ah[16]; int k = ps_capture_audio_read(c, pk.data(), pk.size(), ah); if (k < 0) { ps_capture_audio_close(c); snd = false; snd_try = t + 500ms; } else if (k > 0) { idle = false; const float *f = (const float *)pk.data(); pcm.insert(pcm.end(), f, f + k / 4); if (!acounting) { acounting = true; samples = (uint64_t)(chrono::duration<double>(t - t0).count() * 48000); } uint64_t due = (uint64_t)(chrono::duration<double>(t - t0).count() * 48000); if (due > samples + 9600) samples = due;
        while (pcm.size() >= 960) { uint8_t o[1500]; int e = oe ? opus_encode_float(oe, pcm.data(), 480, o, sizeof o) : -1; pcm.erase(pcm.begin(), pcm.begin() + 960); if (e > 0) try { if (w->a->isOpen()) { w->a->sendFrame(rtc::binary((byte *)o, (byte *)o + e), chrono::duration<double>(samples / 48000.0)); w->sound++; } } catch (const exception &) {} samples += 480; } } }
    if (idle) this_thread::sleep_for(1ms);
  }
  if (c) ps_capture_close(c); if (oe) opus_encoder_destroy(oe); w->stop = true; try { w->pc->close(); } catch (...) {}
}
static void show_end(shared_ptr<show> w) { if (!w) return; w->stop = true; if (w->t.joinable()) w->t.join(); if (w->pt.joinable()) w->pt.join(); try { w->pc->close(); } catch (...) {} }
static string show_start(int h, int kb, const string &prof, bool away) {
  shared_ptr<show> old; { lock_guard l(SH); old = now_; now_.reset(); } show_end(old); { lock_guard l(ERR); last_err.clear(); }
  auto w = make_shared<show>(); w->res = h >= 1080 ? 4 : h >= 720 ? 3 : 2; w->kb = max(1000, min(kb, 40000)); static atomic<unsigned> no{1}; w->id = to_string(no++) + "-" + to_string(rand()); w->pc = make_shared<rtc::PeerConnection>(conf(away)); auto g = make_shared<gather>(); hook(w->pc, g); weak_ptr<show> k = w;
  w->pc->onStateChange([k](rtc::PeerConnection::State s) { if (auto w = k.lock()) { if (s == rtc::PeerConnection::State::Connected) w->live = true; if (s == rtc::PeerConnection::State::Failed || s == rtc::PeerConnection::State::Closed) w->stop = true; } });
  string pr = prof.size() == 6 && prof.find_first_not_of("0123456789abcdefABCDEF") == string::npos ? prof : "42e01f"; uint32_t vs = (uint32_t)rand() | 1, as = vs + 2; rtc::Description::Video v("video", rtc::Description::Direction::SendOnly); v.addH264Codec(96, "level-asymmetry-allowed=1;packetization-mode=1;profile-level-id=" + pr); v.addSSRC(vs, "madhouse", "madhouse", "video"); w->v = w->pc->addTrack(v);
  rtc::Description::Audio a("audio", rtc::Description::Direction::SendOnly); a.addOpusCodec(111, "minptime=10;useinbandfec=1;stereo=1;sprop-stereo=1"); a.addSSRC(as, "madhouse", "madhouse", "audio"); w->a = w->pc->addTrack(a);
  w->vc = make_shared<rtc::RtpPacketizationConfig>(vs, "madhouse", 96, rtc::H264RtpPacketizer::ClockRate); auto vp = make_shared<rtc::H264RtpPacketizer>(rtc::NalUnit::Separator::StartSequence, w->vc, 1150); vp->addToChain(make_shared<rtc::RtcpSrReporter>(w->vc)); vp->addToChain(make_shared<rtc::RtcpNackResponder>(4096)); vp->addToChain(make_shared<rtc::PliHandler>([k] { if (auto w = k.lock()) w->key = true; })); if (away) vp->addToChain(make_shared<rtc::PacingHandler>(max(w->kb * 3000.0, 2e7), 4ms)); w->v->setMediaHandler(vp);
  w->ac = make_shared<rtc::RtpPacketizationConfig>(as, "madhouse", 111, rtc::OpusRtpPacketizer::DefaultClockRate); auto ap = make_shared<rtc::OpusRtpPacketizer>(w->ac); ap->addToChain(make_shared<rtc::RtcpSrReporter>(w->ac)); ap->addToChain(make_shared<rtc::RtcpNackResponder>()); w->a->setMediaHandler(ap);
  rtc::DataChannelInit in; in.reliability.unordered = true; in.reliability.maxRetransmits = 0; w->pad = w->pc->createDataChannel("pad", in);
  w->pad->onMessage([k](rtc::message_variant m) { auto w = k.lock(); if (!w) return; if (auto *s = get_if<string>(&m)) { if ((*s)[0] == 'l') w->loss = atoi(s->c_str() + 1); return; }
    auto &b = get<rtc::binary>(m); auto *d = (const uint8_t *)b.data(); if (b.size() < 15) return; uint32_t q, bt; memcpy(&q, d, 4); memcpy(&bt, d + 4, 4); lock_guard l(w->pm); if (q <= w->seq) return; w->seq = q; ps_pad_state s{bt & 0x11ffff, d[8], d[9], d[10], d[11], d[12], d[13]}; if (memcmp(&s, &w->ps, sizeof s)) { w->ps = s; w->pnew = true; } int n = min<int>(d[14], 2); if (b.size() < 15 + n * 5u) return; w->tn = n; for (int i = 0; i < n; i++) { const uint8_t *e = d + 15 + i * 5; w->tp[i] = {(uint8_t)(e[0] & 127), (uint16_t)min(e[1] | e[2] << 8, 1919), (uint16_t)min(e[3] | e[4] << 8, 1079)}; } });
  w->pc->setLocalDescription(rtc::Description::Type::Offer); string sdp = finished(w->pc, g); if (sdp.empty()) return ""; w->t = thread(show_loop, w); w->pt = thread(pad_loop, w); { lock_guard l(SH); old = now_; now_ = w; } show_end(old); return "{\"id\":" + jesc(w->id) + ",\"sdp\":" + jesc(sdp) + "}";
}

/* ---- MADHOUSE talks to this over 127.0.0.1 */
static string arg(const string &q, const char *k) { string f = string("&") + k + "=", s = "&" + q; size_t a = s.find(f); if (a == string::npos) return ""; a += f.size(); return s.substr(a, s.find('&', a) - a); }
static void serve(int s) {
  timeval tv{15, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); string r; char b[8192]; ssize_t k; size_t e; while ((e = r.find("\r\n\r\n")) == string::npos && r.size() < 65536 && (k = recv(s, b, sizeof b, 0)) > 0) r.append(b, k);
  int code = 404; string out = "no"; char m[8] = "", t[1000] = ""; if (e != string::npos && sscanf(r.c_str(), "%7s %999s", m, t) == 2 && strcasestr(r.substr(0, e).c_str(), "\r\nX-Madhouse: 1")) { const char *cl = strcasestr(r.c_str(), "\r\nContent-Length:"); size_t len = cl && cl < r.c_str() + e ? strtoul(cl + 17, 0, 10) : 0; string body = r.substr(e + 4); while (len < 200000 && body.size() < len && (k = recv(s, b, sizeof b, 0)) > 0) body.append(b, k);
    string u = t, q; if (size_t i = u.find('?'); i != string::npos) { q = u.substr(i + 1); u.resize(i); }
    try { if (u == "/info") { sweep(); shared_ptr<show> w; { lock_guard l(SH); w = now_; } size_t n; { lock_guard l(PEERS); n = peers.size(); } lock_guard l(ERR); out = "{\"v\":" + jesc(LINK_VER) + ",\"far\":" + (far_on ? "1" : "0") + ",\"router\":" + (mapped ? "1" : "0") + ",\"links\":" + to_string(n) + ",\"show\":" + (w && !w->stop && w->live ? "1" : "0") + ",\"frames\":" + to_string(w ? w->frames.load() : 0) + ",\"sound\":" + to_string(w ? w->sound.load() : 0) + ",\"err\":" + jesc(last_err) + "}"; code = 200; }
      else if (u == "/set") { if (string f = arg(q, "far"); f.size()) far_on = f == "1"; if (string f = arg(q, "stun"); f.size()) { lock_guard l(STUN); stun.clear(); for (size_t a = 0; a < f.size();) { size_t c = f.find(',', a); if (c == string::npos) c = f.size(); stun.push_back(f.substr(a, c - a)); a = c + 1; } } code = 200; out = "ok"; }
      else if (u == "/offer") { out = page_offer(body); code = out.empty() ? 500 : 200; }
      else if (u == "/show") { out = show_start(atoi(arg(q, "h").c_str()), atoi(arg(q, "k").c_str()), arg(q, "p"), arg(q, "away") == "1"); code = out.empty() ? 500 : 200; }
      else if (u == "/showanswer") { shared_ptr<show> w; { lock_guard l(SH); w = now_; } if (w && w->id == arg(q, "id")) { w->pc->setRemoteDescription(rtc::Description(body, "answer")); code = 200; out = "ok"; } else { code = 409; out = "Another device opened the screen"; } }
      else if (u == "/showend") { shared_ptr<show> w; { lock_guard l(SH); if (now_ && now_->id == arg(q, "id")) { w = now_; now_.reset(); } } code = 200; out = "ok"; show_end(w); }
      else if (u == "/quit") { code = 200; out = "ok"; running = false; } } catch (const exception &x) { code = 500; out = x.what(); fail(string("link: ") + x.what()); } }
  char h[200]; snprintf(h, sizeof h, "HTTP/1.0 %d X\r\nContent-Type: text/plain\r\nContent-Length: %zu\r\n\r\n", code, out.size()); put(s, h, strlen(h)); put(s, out); close(s);
}
#ifndef MOCK
#include "../hold.h"
#endif
int main() {
#ifndef MOCK
  hold_self();
#endif
  signal(SIGPIPE, SIG_IGN); srand((unsigned)(time(0) ^ getpid())); int l = socket(AF_INET, SOCK_STREAM, 0), one = 1; setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(LK_PORT); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); bool up = false; for (int i = 0; i < 20 && !(up = !::bind(l, (sockaddr *)&a, sizeof a)); i++) sleep(1); if (!up || listen(l, 8)) return 1;
  rtc::InitLogger(rtc::LogLevel::Error, [](rtc::LogLevel, string m) { LOG("%s\n", m.c_str()); }); thread mp(map_loop); LOG("ready\n");
  while (running) { timeval tv{1, 0}; fd_set f; FD_ZERO(&f); FD_SET(l, &f); if (select(l + 1, &f, 0, 0, &tv) <= 0) continue; int s = accept(l, 0, 0); if (s < 0) continue;
#ifdef SO_NOSIGPIPE
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
    thread(serve, s).detach(); }
  close(l); shared_ptr<show> w; { lock_guard g(SH); w = now_; now_.reset(); } show_end(w); mp.join(); { lock_guard g(PEERS); for (auto &p : peers) p->close(); peers.clear(); } this_thread::sleep_for(300ms); _exit(0);
}
