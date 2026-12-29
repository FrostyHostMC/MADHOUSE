/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The connector for Unity games, part of engine.c. Unity keeps its C# world in one module that names its functions, so nothing
 * has to be searched for or known about a game: classes, methods and fields are asked for by name while the game runs. */
#define IL(X) X(void*,domain_get,(void)) X(void**,domain_get_assemblies,(void*,size_t*)) X(void*,assembly_get_image,(void*)) X(void*,class_from_name,(void*,const char*,const char*)) X(const char*,class_get_name,(void*)) X(const char*,class_get_namespace,(void*)) \
 X(void*,class_get_parent,(void*)) X(void*,class_get_declaring_type,(void*)) X(void*,class_get_nested_types,(void*,void**)) X(void*,class_get_methods,(void*,void**)) X(void*,class_get_fields,(void*,void**)) X(void*,class_get_type,(void*)) X(void*,class_get_element_class,(void*)) X(char,class_is_valuetype,(void*)) X(char,class_is_enum,(void*)) X(int,class_value_size,(void*,unsigned*)) X(char,class_is_assignable_from,(void*,void*)) \
 X(const char*,method_get_name,(void*)) X(unsigned,method_get_param_count,(void*)) X(void*,method_get_param,(void*,unsigned)) X(const char*,method_get_param_name,(void*,unsigned)) X(void*,method_get_return_type,(void*)) X(unsigned,method_get_flags,(void*,unsigned*)) X(char*,type_get_name,(void*)) X(int,type_get_type,(void*)) X(void*,class_from_type,(void*)) X(void*,type_get_object,(void*)) X(char,type_is_byref,(void*)) \
 X(const char*,field_get_name,(void*)) X(size_t,field_get_offset,(void*)) X(void*,field_get_type,(void*)) X(int,field_get_flags,(void*)) X(void,field_get_value,(void*,void*,void*)) X(void,field_set_value,(void*,void*,void*)) X(void,field_static_get_value,(void*,void*)) X(void,field_static_set_value,(void*,void*)) \
 X(void*,object_get_class,(void*)) X(void*,object_new,(void*)) X(void*,object_unbox,(void*)) X(void*,value_box,(void*,void*)) X(void*,string_new,(const char*)) X(int,string_length,(void*)) X(u16*,string_chars,(void*)) X(void*,runtime_invoke,(void*,void*,void**,void**)) X(void,runtime_class_init,(void*)) X(u64,gchandle_new,(void*,char)) X(void,gchandle_free,(u64)) X(void*,gchandle_get_target,(u64)) X(unsigned,array_length,(void*)) X(void*,array_new,(void*,size_t)) X(int,array_element_size,(void*)) X(void*,thread_attach,(void*)) X(void*,class_get_method_from_name,(void*,const char*,int))
#define D(r,n,a) static r (*il_##n) a;
IL(D)
#undef D
void *plat_il(const char*name);                          /* a function of the game's C# module, by name */
static char (*il_isgen)(void*); static int (*il_id)(void*); /* il_id: only where objects can move */
#define IO "ilobj"
static void push_ob(lua_State*L,void*o){ if(!o){lua_pushnil(L);return;} u64*u=lua_newuserdatauv(L,8,0); *u=il_gchandle_new(o,0); luaL_setmetatable(L,IO); }
static void*ob(lua_State*L,int i){ u64*u=luaL_testudata(L,i,IO); return u?il_gchandle_get_target(*u):0; }
static int iob_gc(lua_State*L){ u64*u=lua_touserdata(L,1); if(*u){il_gchandle_free(*u);*u=0;} return 0; }
static void push_il16(lua_State*L,void*s){ int n=il_string_length(s); char*b=malloc((size_t)n*3+4); int k=from16(il_string_chars(s),n,b,n*3+4); lua_pushlstring(L,b,k); free(b); }
#define PK(p) lua_pushinteger(L,(lua_Integer)(u64)(p))
/* what a type holds: its code, and the size of an enum's number */
static int icode(void*ty,void**k){ int c=il_type_get_type(ty); *k=0; if(c==0x11||c==0x12||c==0x15||c==0x1C||c==0x1D||c==0x14||c==0x13){*k=il_class_from_type(ty);} if(c==0x15)c=*k&&il_class_is_valuetype(*k)?0x11:0x12; if(c==0x11&&*k&&il_class_is_enum(*k)){unsigned al;int z=il_class_value_size(*k,&al);c=z==1?5:z==2?6:z==8?0xA:8;} return c; }
static int isize(int c,void*k){ switch(c){case 2:case 4:case 5:return 1;case 3:case 6:case 7:return 2;case 8:case 9:case 0xC:return 4;case 0x11:{unsigned al;return il_class_value_size(k,&al);}default:return 8;} }
/* the fields of a struct, looked up once */
typedef struct{char n[64];int at,c;void*k;}ifld; typedef struct{void*k;int n;ifld*f;}istr; static istr*is_;static int nis,cis;
static istr*istruct(void*k){ for(int i=0;i<nis;i++)if(is_[i].k==k)return is_+i; if(nis==cis)is_=realloc(is_,(cis=cis*2+64)*sizeof*is_); istr s={k,0,0}; void*it=0,*f; while((f=il_class_get_fields(k,&it))){ if(il_field_get_flags(f)&0x10)continue; s.f=realloc(s.f,(s.n+1)*sizeof*s.f); ifld*d=s.f+s.n++; const char*n=il_field_get_name(f); snprintf(d->n,64,"%s",n); d->at=(int)il_field_get_offset(f)-16; d->c=icode(il_field_get_type(f),&d->k); } is_[nis]=s; return is_+nis++; }
static void ipush(lua_State*L,int c,void*k,const void*p){ luaL_checkstack(L,12,0);
  switch(c){case 1:lua_pushnil(L);break;case 2:lua_pushinteger(L,*(u8*)p!=0);break;case 3:case 7:lua_pushinteger(L,*(u16*)p);break;case 4:lua_pushinteger(L,*(int8_t*)p);break;case 5:lua_pushinteger(L,*(u8*)p);break;case 6:lua_pushinteger(L,*(int16_t*)p);break;case 8:case 9:lua_pushinteger(L,*(int*)p);break;case 0xA:case 0xB:case 0x18:case 0x19:case 0xF:lua_pushinteger(L,*(lua_Integer*)p);break;case 0xC:lua_pushnumber(L,*(float*)p);break;case 0xD:lua_pushnumber(L,*(double*)p);break;
    case 0xE:{void*s=*(void**)p;if(s)push_il16(L,s);else lua_pushnil(L);break;}
    case 0x11:{istr s=*istruct(k);lua_createtable(L,0,s.n);for(int i=0;i<s.n;i++){ipush(L,s.f[i].c,s.f[i].k,(u8*)p+s.f[i].at);lua_setfield(L,-2,s.f[i].n);}lua_getfield(L,LUA_REGISTRYINDEX,"il.struct");lua_pushvalue(L,-2);lua_pushinteger(L,(lua_Integer)(u64)k);lua_call(L,2,1);lua_remove(L,-2);break;}
    default:{void*o=*(void**)p;if(!o){lua_pushnil(L);break;}void*ok=il_object_get_class(o);const char*n=il_class_get_name(ok);if(!strcmp(n,"String")&&!strcmp(il_class_get_namespace(ok),"System")){push_il16(L,o);break;} if(il_class_is_valuetype(ok)){void*k2;int c2=icode(il_class_get_type(ok),&k2);ipush(L,c2,ok,il_object_unbox(o));if(c2!=0x11){lua_getfield(L,LUA_REGISTRYINDEX,"il.box");lua_insert(L,-2);lua_pushinteger(L,(lua_Integer)(u64)ok);lua_call(L,2,1);}break;} push_ob(L,o);if(il_type_get_type(il_class_get_type(ok))==0x1D){lua_getfield(L,LUA_REGISTRYINDEX,"il.arr");lua_insert(L,-2);PK(il_class_get_element_class(ok));lua_call(L,2,1);}}} }
static void iset(lua_State*L,int c,void*k,void*p,int i){ i=lua_absindex(L,i); luaL_checkstack(L,12,0); if(lua_istable(L,i)&&(c<0xE||c==0x18||c==0x19)){lua_getfield(L,i,"v");iset(L,c,k,p,-1);lua_pop(L,1);return;}
  switch(c){case 2:*(u8*)p=lua_isboolean(L,i)?lua_toboolean(L,i):lua_tointeger(L,i)!=0;break;case 4:case 5:*(u8*)p=(u8)lua_tointeger(L,i);break;case 3:case 6:case 7:*(u16*)p=(u16)lua_tointeger(L,i);break;case 8:case 9:*(int*)p=(int)(lua_isinteger(L,i)?lua_tointeger(L,i):(lua_Integer)lua_tonumber(L,i));break;case 0xA:case 0xB:case 0x18:case 0x19:case 0xF:*(lua_Integer*)p=lua_isinteger(L,i)?lua_tointeger(L,i):(lua_Integer)lua_tonumber(L,i);break;case 0xC:*(float*)p=(float)lua_tonumber(L,i);break;case 0xD:*(double*)p=lua_tonumber(L,i);break;
    case 0xE:*(void**)p=lua_isstring(L,i)?il_string_new(lua_tostring(L,i)):ob(L,i);break;
    case 0x11:{istr s=*istruct(k);if(!lua_istable(L,i))break;for(int j=0;j<s.n;j++){lua_getfield(L,i,s.f[j].n);if(!lua_isnil(L,-1)||s.f[j].c>=0xE)iset(L,s.f[j].c,s.f[j].k,(u8*)p+s.f[j].at,-1);lua_pop(L,1);}break;}
    default:{ if(lua_isstring(L,i)&&lua_type(L,i)==LUA_TSTRING){*(void**)p=il_string_new(lua_tostring(L,i));break;} if(lua_isnil(L,i)||luaL_testudata(L,i,IO)){*(void**)p=ob(L,i);break;} lua_getfield(L,LUA_REGISTRYINDEX,"il.toobj");lua_pushvalue(L,i);lua_pushinteger(L,(lua_Integer)(u64)k);lua_call(L,2,2);
      if(lua_isinteger(L,-1)){void*bk=(void*)lua_tointeger(L,-1),*k2;u8 t[512]={0};int c2=icode(il_class_get_type(bk),&k2);if(isize(c2,bk)<=512){iset(L,c2,bk,t,-2);*(void**)p=il_value_box(bk,t);}}else *(void**)p=ob(L,-2);lua_pop(L,2);}} }
static void iraise(lua_State*L,void*ex){ void*k=il_object_get_class(ex),*m=0,*e2=0; for(void*q=k;q&&!m;q=il_class_get_parent(q))m=il_class_get_method_from_name(q,"get_Message",0); lua_getfield(L,LUA_REGISTRYINDEX,"il.raise"); lua_pushfstring(L,"%s.%s",il_class_get_namespace(k),il_class_get_name(k)); void*s=m?il_runtime_invoke(m,ex,0,&e2):0; if(s&&!e2)push_il16(L,s);else lua_pushliteral(L,"");push_ob(L,ex);lua_call(L,3,1);lua_error(L); }
#define KP(i) ((void*)luaL_checkinteger(L,i))
static int il_find(lua_State*L){ size_t n;void**a=il_domain_get_assemblies(il_domain_get(),&n);const char*ns=luaL_checkstring(L,1),*nm=luaL_checkstring(L,2);for(size_t i=0;i<n;i++){void*im=il_assembly_get_image(a[i]);void*k=im?il_class_from_name(im,ns,nm):0;if(k){PK(k);return 1;}}return 0;}
static int il_nested(lua_State*L){void*it=0,*k;while((k=il_class_get_nested_types(KP(1),&it)))if(!strcmp(il_class_get_name(k),luaL_checkstring(L,2))){PK(k);return 1;}return 0;}
static int il_info(lua_State*L){void*k=KP(1);lua_pushstring(L,il_class_get_namespace(k));lua_pushstring(L,il_class_get_name(k));void*p=il_class_get_parent(k),*d=il_class_get_declaring_type(k);if(p)PK(p);else lua_pushnil(L);if(d)PK(d);else lua_pushnil(L);lua_pushboolean(L,il_class_is_valuetype(k));lua_pushboolean(L,il_class_is_enum(k));void*e=0;int c=il_type_get_type(il_class_get_type(k));if(c==0x1D||c==0x14)e=il_class_get_element_class(k);if(e)PK(e);else lua_pushnil(L);return 7;}
static void itype(lua_State*L,void*t){void*k;int c=icode(t,&k);char*n=il_type_get_name(t);lua_createtable(L,0,4);lua_pushinteger(L,c);lua_setfield(L,-2,"c");PK(k);lua_setfield(L,-2,"k");lua_pushstring(L,n?n:"?");lua_setfield(L,-2,"n");lua_pushboolean(L,il_type_is_byref(t));lua_setfield(L,-2,"r");}
static int il_methods(lua_State*L){void*k=KP(1),*it=0,*m;lua_newtable(L);int n=0;while((m=il_class_get_methods(k,&it))){unsigned fl2,f=il_method_get_flags(m,&fl2);int np=il_method_get_param_count(m);lua_createtable(L,0,6);PK(m);lua_setfield(L,-2,"m");lua_pushstring(L,il_method_get_name(m));lua_setfield(L,-2,"n");if(il_isgen&&il_isgen(m)){lua_pushboolean(L,1);lua_setfield(L,-2,"g");}lua_pushboolean(L,f&0x10);lua_setfield(L,-2,"s");itype(L,il_method_get_return_type(m));lua_setfield(L,-2,"r");lua_createtable(L,np,0);for(int i=0;i<np;i++){itype(L,il_method_get_param(m,i));const char*pn=il_method_get_param_name(m,i);lua_pushstring(L,pn?pn:"");lua_setfield(L,-2,"pn");lua_rawseti(L,-2,i+1);}lua_setfield(L,-2,"p");lua_rawseti(L,-2,++n);}return 1;}
static int il_fields(lua_State*L){void*k=KP(1),*it=0,*f;lua_newtable(L);while((f=il_class_get_fields(k,&it))){int fl=il_field_get_flags(f);lua_createtable(L,0,5);PK(f);lua_setfield(L,-2,"f");lua_pushboolean(L,fl&0x10);lua_setfield(L,-2,"s");lua_pushboolean(L,fl&0x40);lua_setfield(L,-2,"lit");itype(L,il_field_get_type(f));lua_setfield(L,-2,"t");lua_setfield(L,-2,il_field_get_name(f));}return 1;}
/* call(method, object, ...): arguments follow the method's own types; a by-reference one is a table with .v and is read back */
static int il_call(lua_State*L){ void*m=KP(1);int np=il_method_get_param_count(m),na=lua_gettop(L)-2;if(na<np)lua_settop(L,2+np); void*pa[32];u8 st[32][64];void*big[32];int nb=0;if(np>32)return luaL_error(L,"too many arguments"); struct{int c,r;void*k;}t[32];
  u8 self[1024];void*o=0;if(luaL_testudata(L,2,IO)){o=ob(L,2);if(!o)return luaL_error(L,"this object no longer exists");}else if(lua_istable(L,2)){lua_getfield(L,LUA_REGISTRYINDEX,"il.kof");lua_pushvalue(L,2);lua_call(L,1,1);void*k=(void*)lua_tointeger(L,-1);lua_pop(L,1);if(!k||isize(0x11,k)>1024)return luaL_error(L,"no such object");memset(self,0,sizeof self);iset(L,0x11,k,self,2);o=self;}
  else if(lua_type(L,2)==LUA_TSTRING)o=il_string_new(lua_tostring(L,2));
  for(int i=0;i<np;i++){void*ty=il_method_get_param(m,i);t[i].c=icode(ty,&t[i].k);t[i].r=il_type_is_byref(ty);int z=isize(t[i].c,t[i].k);void*p=st[i];if(z>64){p=big[nb++]=calloc(1,z);}else memset(p,0,64);if(t[i].r&&t[i].c!=0x11){if(lua_istable(L,3+i)){lua_getfield(L,3+i,"v");iset(L,t[i].c,t[i].k,p,-1);lua_pop(L,1);}}else iset(L,t[i].c,t[i].k,p,3+i);pa[i]=t[i].c>=0xE&&t[i].c!=0x11&&t[i].c!=0x18&&t[i].c!=0x19&&!t[i].r?*(void**)p:p;}
  crumb(0,o,il_method_get_name(m)); void*ex=0,*r=il_runtime_invoke(m,o,pa,&ex); incall_--; if(ex){while(nb)free(big[--nb]);iraise(L,ex);}
  void*rk;int rc=icode(il_method_get_return_type(m),&rk); if(rc==1)lua_pushnil(L);else if(rc==0xE||rc==0x12||rc==0x1C||rc==0x1D||rc==0x14)ipush(L,rc,rk,&r);else if(r)ipush(L,rc,rk,il_object_unbox(r));else lua_pushnil(L);
  for(int i=0;i<np;i++)if(t[i].r&&lua_istable(L,3+i)){ipush(L,t[i].c,t[i].k,pa[i]);if(t[i].c==0x11){lua_pushnil(L);while(lua_next(L,-2)){lua_pushvalue(L,-2);lua_insert(L,-2);lua_settable(L,3+i);}lua_pop(L,1);}else lua_setfield(L,3+i,"v");}
  if(o==self){void*k;lua_getfield(L,LUA_REGISTRYINDEX,"il.kof");lua_pushvalue(L,2);lua_call(L,1,1);k=(void*)lua_tointeger(L,-1);lua_pop(L,1);ipush(L,0x11,k,self);lua_pushnil(L);while(lua_next(L,-2)){lua_pushvalue(L,-2);lua_insert(L,-2);lua_settable(L,2);}lua_pop(L,1);}
  while(nb)free(big[--nb]); return 1; }
static int il_get(lua_State*L){void*f=KP(1),*k;int c=icode(il_field_get_type(f),&k);u8 b[1024]={0};if(isize(c,k)>1024)return luaL_error(L,"field too large");if(lua_isnil(L,2)||lua_isnone(L,2))il_field_static_get_value(f,b);else{void*o=ob(L,2);if(!o)return luaL_error(L,"this object no longer exists");il_field_get_value(o,f,b);}ipush(L,c,k,b);return 1;}
static int il_put(lua_State*L){void*f=KP(1),*k;int c=icode(il_field_get_type(f),&k);u8 b[1024]={0};if(isize(c,k)>1024)return luaL_error(L,"field too large");iset(L,c,k,b,3);void*v=c==0xE||c==0x12||c==0x1C||c==0x1D||c==0x14?*(void**)b:(void*)b;if(lua_isnil(L,2))il_field_static_set_value(f,v);else{void*o=ob(L,2);if(!o)return luaL_error(L,"this object no longer exists");il_field_set_value(o,f,v);}return 0;}
static int il_new(lua_State*L){void*k=KP(1);il_runtime_class_init(k);push_ob(L,il_object_new(k));return 1;}
static int il_kls(lua_State*L){void*o=ob(L,1);if(!o)return 0;PK(il_object_get_class(o));return 1;}
static int il_same(lua_State*L){lua_pushboolean(L,ob(L,1)==ob(L,2));return 1;}
static int il_isa(lua_State*L){lua_pushboolean(L,il_class_is_assignable_from(KP(2),KP(1)));return 1;}
static int il_idof(lua_State*L){void*o=ob(L,1);lua_pushinteger(L,il_id?(lua_Integer)(int)il_id(o):(lua_Integer)(u64)o);return 1;}
static int il_tyob(lua_State*L){push_ob(L,il_type_get_object(il_class_get_type(KP(1))));return 1;}
static int il_len(lua_State*L){void*o=ob(L,1);if(!o)return 0;lua_pushinteger(L,il_array_length(o));return 1;}
static int il_at(lua_State*L){void*o=ob(L,1);lua_Integer i=luaL_checkinteger(L,2);if(!o||i<0||i>=il_array_length(o))return luaL_error(L,"index");void*ek=il_class_get_element_class(il_object_get_class(o)),*k;int c=icode(il_class_get_type(ek),&k);u8*p=(u8*)o+32+(size_t)i*isize(c,ek);if(lua_gettop(L)>2){iset(L,c,ek,p,3);return 0;}ipush(L,c,ek,p);return 1;}
static int il_newa(lua_State*L){push_ob(L,il_array_new(KP(1),luaL_checkinteger(L,2)));return 1;}
static void iclass(void*k,int cl[2]){ cl[0]=cl[1]=1; istr t=*istruct(k); for(int j=0;j<t.n;j++){ if(t.f[j].at>15)continue; if(t.f[j].c==0x11){int in[2];iclass(t.f[j].k,in);int z=isize(0x11,t.f[j].k),o=t.f[j].at/8;if(!in[0])cl[o]=0;if(z>8&&!in[1]&&o==0)cl[1]=0;}else if(t.f[j].c!=0xC&&t.f[j].c!=0xD)cl[t.f[j].at/8]=0;} }
/* ---------- patches: standing in front of a game method ---------- */
#include "hookcode.h"
#define IHN 512
typedef struct{u64 g[6];double x[8][2];u64 rax,rdx;double x0[2],x1[2];}iregs; extern char il_thunks[],il_space[]; typedef struct{int c,r,sz;void*k;}iarg;
enum{IH_PATCH,IH_TICK,IH_DELE};
static struct{void**m;void*orig;u8*clone;int inst,np,big,kind,pre,post,how;iarg a[16],ret;}ih[IHN];static int nih;static volatile int iltick=-1;static void iframe(void); static void*(*il_raise)(void*);
int plat_code_read(const void*at,void*to,size_t n);int plat_code_write(void*at,const void*from,size_t n);
static int isref(int c){return c>=0xE&&c!=0x11&&c!=0xF&&c!=0x18&&c!=0x19;}
/* where each argument sits. Small structs travel in registers and are gathered in tmp; back puts them there again */
static void iwalk(int n,iregs*r,u64*st,void**pp,u8 tmp[][16],int back){ int g=0,x=0,s=0;if(ih[n].big)g++;if(ih[n].inst)pp[0]=&r->g[g++];
  for(int i=0;i<ih[n].np;i++){iarg*a=&ih[n].a[i];void**o=&pp[i+1];if(a->r||(a->c!=0x11&&a->c!=0xC&&a->c!=0xD)){*o=g<6?(void*)&r->g[g++]:(void*)&st[s++];if(a->r)*o=*(void**)*o;continue;}if(a->c==0xC||a->c==0xD){*o=x<8?(void*)r->x[x++]:(void*)&st[s++];continue;}
    if(a->sz>16){*o=&st[s];s+=(a->sz+7)/8;continue;} int nw=a->sz>8?2:1,cl[2];iclass(a->k,cl);int ng=!cl[0]+(nw>1&&!cl[1]),nx=nw-ng;if(g+ng>6||x+nx>8){*o=&st[s];s+=nw;continue;}for(int w=0;w<nw;w++){void*q=cl[w]?(void*)r->x[x++]:(void*)&r->g[g++];if(back)memcpy(q,tmp[i]+w*8,8);else memcpy(tmp[i]+w*8,q,8);}*o=tmp[i];} }
typedef struct{int n,post,skip,rc,ac;void**pp;void*rp;}hkc;
static int hk_lua(lua_State*L){ hkc*c=lua_touserdata(L,1);int n=c->n;iarg*e=&ih[n].ret;luaL_checkstack(L,40,0); lua_getfield(L,LUA_REGISTRYINDEX,"il.onhook");lua_pushinteger(L,n);lua_pushboolean(L,c->post);if(ih[n].inst)push_ob(L,*(void**)c->pp[0]);else lua_pushnil(L);
  lua_newtable(L);for(int i=0;i<ih[n].np;i++){ipush(L,ih[n].a[i].c,ih[n].a[i].k,c->pp[i+1]);lua_rawseti(L,-2,i+1);} if(e->c!=1&&c->post){ipush(L,e->c,e->k,c->rp);lua_setfield(L,-2,"r");} int A=lua_gettop(L);lua_pushvalue(L,A);lua_insert(L,2);lua_call(L,4,3);
  c->skip=lua_toboolean(L,-3);c->rc=lua_toboolean(L,-2);c->ac=lua_toboolean(L,-1); if(c->ac)for(int i=0;i<ih[n].np;i++){lua_rawgeti(L,2,i+1);iset(L,ih[n].a[i].c,ih[n].a[i].k,c->pp[i+1],-1);lua_pop(L,1);}
  if(e->c!=1&&(c->rc||(!c->post&&c->skip))){lua_getfield(L,2,"r");if(!lua_isnil(L,-1)||isref(e->c))iset(L,e->c,e->k,c->rp,-1);} return 0; }
static void hk_do(hkc*c){lua_State*L=G.L;int top=lua_gettop(L);if(!lua_checkstack(L,8))return;lua_pushcfunction(L,hk_lua);lua_pushlightuserdata(L,c);if(run(L,1,0,5.0))c->skip=c->rc=c->ac=0;lua_settop(L,top);}
/* gives the address to carry on at with the original arguments, or 0 when the answer is already in place */
__attribute__((used)) void*il_enter(u64 n,iregs*r,u64*st){
  if(ih[n].kind==IH_TICK){if(iltick<0){iltick=(int)n;G.ready=1;}if((int)n==iltick)iframe();return ih[n].orig;}
  int away=!G.L||!pthread_equal(pthread_self(),G.tid)||G.busy>8; iarg*e=&ih[n].ret;
  if(ih[n].kind==IH_DELE){ if(away){r->rax=r->rdx=0;r->x0[0]=0;return 0;} } else if(away||!(ih[n].pre||ih[n].post))return ih[n].orig;
  void*pp[17];u8 tmp[16][16];u64 rb[2]={0};memset(tmp,0,sizeof tmp);iwalk((int)n,r,st,pp,tmp,0);void*rp=ih[n].big?(void*)r->g[0]:(void*)rb; if(ih[n].big)memset(rp,0,e->sz); hkc c={.n=(int)n,.pp=pp,.rp=rp};
  if(ih[n].kind==IH_DELE)hk_do(&c); else {
    if(ih[n].pre)hk_do(&c);
    if(!c.skip&&!ih[n].post){if(c.ac)iwalk((int)n,r,st,pp,tmp,1);return ih[n].orig;}
    if(!c.skip){void*pa[16],*ex=0;for(int i=0;i<ih[n].np;i++)pa[i]=isref(ih[n].a[i].c)&&!ih[n].a[i].r?*(void**)pp[i+1]:pp[i+1];
      void*v=il_runtime_invoke(ih[n].clone,ih[n].inst?*(void**)pp[0]:0,pa,&ex); if(ex){r->g[0]=(u64)ex;if(il_raise)return(void*)il_raise;v=0;} if(e->c!=1){if(isref(e->c))*(void**)rp=v;else if(v)memcpy(rp,il_object_unbox(v),e->sz);}}
    if(ih[n].post){c.post=1;hk_do(&c);} }
  if(ih[n].big)r->rax=r->g[0];else if(e->c==0xC||e->c==0xD)memcpy(r->x0,rb,8);else if(e->c==0x11){int cl[2],gi=0,xi=0;iclass(e->k,cl);for(int w=0;w<2;w++)memcpy(cl[w]?(xi++?(void*)r->x1:(void*)r->x0):(gi++?(void*)&r->rdx:(void*)&r->rax),rb+w,8);}else r->rax=rb[0]; return 0; }
static int isig(int n,void*m,void*sig){ unsigned f2; ih[n].inst=sig==m&&!(il_method_get_flags(m,&f2)&0x10);ih[n].np=il_method_get_param_count(sig);if(ih[n].np>16)return -3;
  for(int i=0;i<ih[n].np;i++){void*t=il_method_get_param(sig,i);iarg*a=&ih[n].a[i];a->c=icode(t,&a->k);a->r=il_type_is_byref(t);a->sz=isize(a->c,a->k);}iarg*e=&ih[n].ret;e->c=icode(il_method_get_return_type(sig),&e->k);e->sz=e->c==1?0:isize(e->c,e->k);ih[n].big=e->c==0x11&&e->sz>16;return 0; }
static void*ithunk(int n){return il_thunks+n*16;}
/* first choice: move the start of the method, which catches every call to it. Otherwise only its pointer, which catches calls the engine makes */
static int ihook(void*m,int kind,int*how){ for(int i=0;i<nih;i++)if(ih[i].m==m){*how=ih[i].how;return i;} if(nih==IHN)return -1; void**mp=m; if(!mp[0])return -2; int n=nih; ih[n].m=mp;ih[n].orig=mp[0];ih[n].kind=kind;if(isig(n,m,m))return -3; nih++; *how=0;
  u8*c=ih[n].clone=malloc(256);memset(c,0,256);memcpy(c,m,96);
  if(kind==IH_PATCH){ u8 b[256],t[128],j[14];int used,len=-1;u8*sp=(u8*)il_space+n*128; if(!plat_code_read(mp[0],b,sizeof b)&&(len=hk_move(b,sizeof b,(u64)mp[0],t,sizeof t,(u64)sp,&used))>0&&!plat_code_write(sp,t,used)){ ih[n].orig=sp;*(void**)c=sp;if(mp[1]==mp[0])((void**)c)[1]=sp;hk_jump(j,(u64)ithunk(n));__sync_synchronize();
      if(!plat_code_write(mp[0],j,14)){*how=ih[n].how=1;return n;} plat_code_write(mp[0],b,14); } ih[n].orig=mp[0];*(void**)c=mp[0]; }
  void*o=mp[0],*to=ithunk(n); __atomic_store_n(mp,to,__ATOMIC_RELEASE); if(mp[1]==o)__atomic_store_n(mp+1,to,__ATOMIC_RELEASE); return n; }
/* hook(method, class) -> number, 1 when every call is caught. The class keeps overridable methods as pairs (code, method) */
static int il_hook(lua_State*L){ void*m=KP(1),*k=KP(2);int how=0;if(il_class_is_valuetype(k))return luaL_error(L,"methods of structs can't be patched");int n=ihook(m,IH_PATCH,&how);if(n<0)return luaL_error(L,n==-1?"too many patches":n==-2?"this game doesn't contain the method's code":"this method can't be patched");
  if(!how){u64*w=(u64*)k;int was=G.safe;G.safe=1;for(int i=16;i<4096;i+=8){if(!ok(w+i,64))break;for(int j=0;j<8;j++)if(w[i+j]==(u64)m&&w[i+j-1]==(u64)ih[n].orig)__atomic_store_n(w+i+j-1,(u64)ithunk(n),__ATOMIC_RELEASE);}G.safe=was;}lua_pushinteger(L,n);lua_pushboolean(L,how);return 2;}
static int il_hookset(lua_State*L){int n=(int)luaL_checkinteger(L,1);if(n<0||n>=nih)return 0;ih[n].pre=lua_toboolean(L,2);ih[n].post=lua_toboolean(L,3);return 0;}
/* a delegate the game can call: the game's own constructor builds it around a copy of a method whose code is one of our entries */
static int il_dele(lua_State*L){ void*k=KP(1),*inv=il_class_get_method_from_name(k,"Invoke",-1),*ctor=il_class_get_method_from_name(k,".ctor",2);if(!inv||!ctor)return luaL_error(L,"not a delegate");if(nih==IHN)return luaL_error(L,"too many callbacks");int n=nih; ih[n].kind=IH_DELE;if(isig(n,0,inv))return luaL_error(L,"too many arguments"); nih++;
  u8*c=ih[n].clone=calloc(1,256);memcpy(c,inv,96);void*to=ithunk(n);void*o=*(void**)c;*(void**)c=to;if(((void**)c)[1]==o)((void**)c)[1]=to; unsigned f2,f=il_method_get_flags(c,&f2); if(!(f&0x10))for(int i=16;i<94;i+=2){u16*q=(u16*)(c+i),was=*q;if(was!=(u16)f)continue;*q=(was|0x10)&~0x40;if(il_method_get_flags(c,&f2)==((f|0x10)&~0x40u))break;*q=was;}
  ih[n].m=(void**)c;void*d=il_object_new(k),*pa[2]={0,&c},*ex=0;il_runtime_invoke(ctor,d,pa,&ex);if(ex)iraise(L,ex);lua_pushinteger(L,n);push_ob(L,d);return 2;}
extern const char eng_cil[],eng_bcl[],eng_unity[],eng_loaders[];extern const unsigned eng_cil_len,eng_bcl_len,eng_unity_len,eng_loaders_len;
static void iframe(void){ static int busy; if(busy)return; busy=1; frame(); busy=0; }
static int unity_lua(lua_State*L){
  luaL_newmetatable(L,IO);lua_pushcfunction(L,iob_gc);lua_setfield(L,-2,"__gc");lua_pushcfunction(L,il_same);lua_setfield(L,-2,"__eq");lua_pop(L,1);
  static const luaL_Reg f[]={{"find",il_find},{"nested",il_nested},{"info",il_info},{"methods",il_methods},{"fields",il_fields},{"call",il_call},{"get",il_get},{"put",il_put},{"new",il_new},{"klass",il_kls},{"same",il_same},{"isa",il_isa},{"tyob",il_tyob},{"id",il_idof},{"len",il_len},{"at",il_at},{"newa",il_newa},{"hook",il_hook},{"hookset",il_hookset},{"dele",il_dele},{0,0}};
  luaL_newlib(L,f);lua_setfield(L,LUA_REGISTRYINDEX,"il"); static const struct{const char*n;const char*s;const unsigned*z;}S[]={{"=cil",eng_cil,&eng_cil_len},{"=bcl",eng_bcl,&eng_bcl_len},{"=unity",eng_unity,&eng_unity_len},{"=loaders",eng_loaders,&eng_loaders_len}};
  for(int i=0;i<4;i++){if(luaL_loadbufferx(L,S[i].s,*S[i].z,S[i].n,"t")){eng_log("%s",lua_tostring(L,-1));return -1;}lua_pushvalue(L,LUA_REGISTRYINDEX);if(run(L,1,0,30.0))return -1;} return 0; }
static void*ifind(const char*ns,const char*c,const char*m,int np){ size_t n;void**a=il_domain_get_assemblies(il_domain_get(),&n);for(size_t i=0;i<n;i++){void*im=il_assembly_get_image(a[i]);void*k=im?il_class_from_name(im,ns,c):0;if(k)return il_class_get_method_from_name(k,m,np);}return 0; }
int eng_boot_unity(void){
  G.t0=plat_now();G.safe=1;is_unity=1;if(pipe(G.pipe))return -1;eng_openlog(); const char*miss=0; for(int t=0;t<240;t++){ miss=0;
#define F(r,n,a) il_##n=plat_il("il2cpp_" #n);if(!il_##n&&strcmp(#n,"method_get_param_name"))miss=#n;
    IL(F)
#undef F
    if(!miss)break; usleep(500000);} il_raise=plat_il("il2cpp_raise_exception");il_isgen=plat_il("il2cpp_method_is_generic");il_id=plat_il("madhouse_id"); if(miss){eng_log("refused: this game's C# module doesn't offer %s",miss);eng_why="this game's C# module keeps its functions to itself";return -2;}
  size_t n=0; for(int t=0;t<240;t++){void*d=il_domain_get();if(d){n=0;il_domain_get_assemblies(d,&n);if(n>5)break;}usleep(500000);} if(n<=5){eng_why="the game's C# side never started";return -3;} usleep(3000000); il_thread_attach(il_domain_get()); eng_log("Unity: %d C# parts in this game",(int)n);
  static const struct{const char*ns,*c,*m;int np;}T[]={{"UnityEngine","UnitySynchronizationContext","ExecuteTasks",0},{"UnityEngine.EventSystems","EventSystem","Update",0},{"UnityEngine","SetupCoroutine","InvokeMoveNext",2},{"UnityEngine.Rendering","RenderPipelineManager","DoRenderLoop_Internal",4}};
  for(size_t i=0;i<sizeof T/sizeof*T&&iltick<0;i++){void*m=ifind(T[i].ns,T[i].c,T[i].m,T[i].np);if(!m){eng_log("no %s.%s here",T[i].c,T[i].m);continue;}int hw,h=ihook(m,IH_TICK,&hw);eng_log("frame signal: trying %s.%s (%d)",T[i].c,T[i].m,h);for(int w=0;w<80&&iltick<0&&h>=0;w++)usleep(100000);}
  if(iltick<0){eng_log("refused: no once-a-frame signal");eng_why="the game's frame clock wasn't found";return -6;} eng_log("frame signal found");return 0;
}
