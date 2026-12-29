using System.Globalization;using System; using System.Collections; using System.Collections.Generic; using System.Drawing; using System.Windows.Forms; using GTA.Native;
#pragma warning disable
namespace GTA.@base {
  public partial interface iBaseObject {
    bool Exists();
  }
  public partial interface iHandleObject : System.IEquatable<iHandleObject>, iBaseObject {
    int Handle { get; }
    System.Object Metadata { get; }
  }
  public partial interface iGroup : System.Collections.Generic.IEnumerable<Ped> {
    int MemberCount { get; }
    Ped Leader { get; }
    bool AddMember(Ped ped);
  }
  public partial interface iPositioned {
    Vector3 Position { get; set; }
  }
  public partial interface iRotatable {
    float Heading { get; set; }
    GTA.Vector3 Direction { get; }
  }
  public partial interface iInteriorObject {
    GTA.Room CurrentRoom { get; set; }
  }
  public partial interface iModelObject {
    GTA.Model Model { get; }
  }
  public partial interface iVisibleObject {
    bool Visible { set; }
  }
  public partial interface iRequestable {
    void NoLongerNeeded();
  }
  public partial interface iDeletable {
    void Delete();
  }
  public partial interface iBurnable {
    bool isOnFire { get; set; }
  }
  public partial interface iFreezable {
    bool FreezePosition { set; }
  }
  public partial interface iForce {
    void ApplyForce(Vector3 Direction, Vector3 Rotation);
    void ApplyForce(Vector3 Direction);
    void ApplyForceRelative(Vector3 Direction, Vector3 Rotation);
    void ApplyForceRelative(Vector3 Direction);
    Vector3 Velocity { get; set; }
  }
  public partial interface iAddressableObject {
    int MemoryAddress { get; }
  }
  public partial interface iMissionObject {
    bool isRequiredForMission { get; set; }
  }
  public partial interface iD3DObject {
    int GetD3DObjectID(bool retrieveNew);
    void Unload(bool permanent);
    void Reload();
  }
  public partial interface iComplexObject : iHandleObject, iPositioned, iRotatable, iInteriorObject, iModelObject, iRequestable, iVisibleObject, iBurnable, iFreezable, iForce, iDeletable, iAddressableObject {
  }
}
namespace GTA {
  public enum ScriptState {
		Empty,
		NoneFound,
		Loading,
		Loaded, 
		Starting,
		Running,
		Aborting,
		Aborted,
	}
  public enum ScriptAction {
		Idle,
		LoadScripts,
		StartScripts,
		RestartScripts,
		AbortScripts,
		RemoveAllScripts,
		ReloadAndStartScripts,
	}
  [System.Flags] public enum AnimationFlags {
		None = 0,
		Unknown01 = 1,
		Unknown02 = 2,
		Unknown03 = 4,
		Unknown04 = 8,
		Unknown05 = 16,
		Unknown06 = 32,
		Unknown07 = 64,
		Unknown08 = 128,
		Unknown09 = 256,
		Unknown10 = 512,
		Unknown11 = 1024,
		Unknown12 = 2048,
		
	}
  public enum BorderType {
		None,
		Raised,
		Lowered,
	}
  public enum ExplosionType {
		Default,
		Molotov,
		Rocket,
	}
  public enum GarageType {
		Unknown3 = 3,
		Unknown4 = 4,
	}
  public enum NetworkMode {
		Singleplayer,
		MultiplayerLAN,
		MultiplayerLive,
		MultiplayerLiveRanked,
	}
  public enum GameMode {
		None = -1,
		Deathmatch = 0,
		TeamDeathmatch = 1,
		MafiyaWork  = 2,
		TeamMafiyaWork = 3,
		TeamCarJackCity = 4,
		CarJackCity = 5,
		Race = 6,
		GTARace = 7,
		PartyMode = 8,
		Unknown_9 = 9, 
		CopsAndCrooks = 10, 
		Unknown_11 = 11,  
		TurfWar = 12,
		DealBreaker = 13,
		HangmansNOOSE = 14,
		BombDaBaseII = 15,
		FreeMode = 16,
	}
  public enum GroundType {
		NextBelowCurrent,
		NextAboveCurrent,
		Closest,
		Lowest,
		Highest,
	}
  public enum TextAlignment {
		
		
		
		

		
		
		
		Top = 0, 

		
		
		
		Left = 0, 

		
		
		
		Center = 1, 

		
		
		
		Right = 2, 

		
		
		
		VerticalCenter = 4, 

		
		
		
		Bottom = 8, 

		
		
		
		WordBreak = 16, 

		
		
		
		SingleLine = 32, 

		
		
		
		ExpandTabs = 64, 

		
		
		
		NoClip = 256, 

		
		
		
		
	}
  public enum FontEffect {
		None,
		Shadow,
		Edge,
	}
  public enum FontScaling {
		
		
		
		FontSize,
		
		
		
		ScreenUnits,
		
		
		
		Pixel,
	}
  public enum Bone {
		
		
		
		
		
		
		
		
		
		
		
		
		
		

		Root					= 0,
		Pelvis					= 0x1A1,
		Spine					= 0x4B2,
		Spine1					= 0x4B3,
		Spine2					= 0x36A0,
		Spine3					= 0x36A1,
		Neck					= 0x4B4,
		Head					= 0x4B5,
		NeckRoll				= 0x37A0,

		LeftClavicle			= 0x4C0, 
		LeftUpperarm			= 0x4C1,
		LeftForearm				= 0x4C2,
		LeftHand				= 0x4C3,
		LeftFinger0				= 0x35D0,
		LeftFinger01			= 0x35D1,
		LeftFinger02			= 0x35D2,
		LeftFinger1				= 0x35D3,
		LeftFinger11			= 0x35D4,
		LeftFinger12			= 0x35D5,
		LeftFinger2				= 0x35D6,
		LeftFinger21			= 0x35D7,
		LeftFinger22			= 0x35D8,
		LeftFinger3				= 0x35D9,
		LeftFinger31			= 0x35E0,
		LeftFinger32			= 0x35E1,
		LeftFinger4				= 0x35E2,
		LeftFinger41			= 0x35E3,
		LeftFinger42			= 0x35E4,
		LeftForearmTwist		= 0x38A1,
		LeftForearmTwist1		= 0x38A2,
		LeftUpperarmRoll		= 0x38A0,
		LeftArmRoll				= 0x3DF1,
		LeftThigh				= 0x1A2,
		LeftCalf				= 0x1A3,
		LeftFoot				= 0x1A4,
		LeftToe					= 0x1A5,
		LeftCalfRoll			= 0x38B0,

		RightClavicle			= 0x4C7,
		RightUpperarm			= 0x4C8,
		RightForearm			= 0x4C9,
		RightHand				= 0x4D0,
		RightFinger0			= 0x35B0,
		RightFinger01			= 0x35B1,
		RightFinger02			= 0x35B2,
		RightFinger1			= 0x35B3,
		RightFinger11			= 0x35B4,
		RightFinger12			= 0x35B5,
		RightFinger2			= 0x35B6,
		RightFinger21			= 0x35B7,
		RightFinger22			= 0x35B8,
		RightFinger3			= 0x35B9,
		RightFinger31			= 0x35C0,
		RightFinger32			= 0x35C1,
		RightFinger4			= 0x35C2,
		RightFinger41			= 0x35C3,
		RightFinger42			= 0x35C4,
		RightForearmTwist		= 0x39A1,
		RightForearmTwist1		= 0x39A2,
		RightUpperarmRoll		= 0x39A0,
		RightArmRoll			= 0x3E01,
		RightThigh				= 0x1A7,
		RightCalf				= 0x1A8,
		RightFoot				= 0x1A9,
		RightToe				= 0x4B0,
		RightCalfRoll			= 0x39B0,

		FaceLeftBrowJointA		= 0x78F7,
		FaceLeftBrowJointB		= 0x78F8,
		FaceLeftLidJoint		= 0x78F9,
		FaceLeftCheekJoint		= 0x78FB,
		FaceLeftEyeJoint		= 0x78FC,
		FaceLeftCornerJointA	= 0x7903,
		FaceLeftCornerJointB	= 0x79F4,
		FaceLeftJawJointA		= 0x7904,
		FaceLeftJawJointB		= 0x7905,
		FaceLeftLipUpJointA		= 0x7906,

		FaceRightBrowJointA		= 0x7907,
		FaceRightBrowJointB		= 0x7908,
		FaceRightLidJoint		= 0x7909,
		FaceRightCheekJoint		= 0x790A,
		FaceRightEyeJoint		= 0x790B,
		FaceRightCornerJointA	= 0x790C,
		FaceRightCornerJointB	= 0x79F3,
		FaceRightJawJointA		= 0x7913,
		FaceRightJawJointB		= 0x7914,
		FaceRightLipUpJointA	= 0x7915,

		FaceCentralLowLidJoint	= 0x78FA,
		FaceCentralJawJointA	= 0x7916,

		HDFaceCentralBrow			= 0x7F94, 
		HDFaceCentralJaw			= 0x7F9B,
		HDFaceLeftLowerLip			= 0x7FA7,
		HDFaceRightLowerLip			= 0x7FA6,
		HDFaceLeftBrow				= 0x7F9A,
		HDFaceLeftMouthCorner		= 0x7FA5,
		HDFaceLeftEyeball			= 0x7F98,
		HDFaceLeftEyelid			= 0x7F99,
		HDFaceLeftUpperLip			= 0x7F9D,
		HDFaceRightBrow				= 0x7F95,
		HDFaceRightMouthCorner		= 0x7FA4,
		HDFaceRightEyeball			= 0x7F97,
		HDFaceRightEyelid			= 0x7F96,
		HDFaceRightUpperLip			= 0x7F9C,
		HDFaceLeftBrowJointB		= 0x0A917,
		HDFaceLeftBrowJointA		= 0x0A905,
		HDFaceForehead				= 0x0A8F6,
		HDFaceLeftEyeJoint			= 0x0A8F7,
		HDFaceLeftUpperCheekJoint	= 0x0A8F8,
		HDFaceLeftLipCornerJoint	= 0x0A8F9,
		HDFaceLeftLowCheekJoint		= 0x0A8FA,
		HDFaceLeftUpperLipJoint		= 0x0A8FB,
		HDFaceLeftUpperLidJoint		= 0x0A8FC,
		HDFaceLeftLowerLidJoint		= 0x0A903,
		HDFaceRightBrowJointA		= 0x0A904,
		HDFaceRightEyeJoint			= 0x0A916,
		HDFaceRightUpperLidJoint	= 0x0A906,
		HDFaceRightLowerLidJoint	= 0x0A907,
		HDFaceRightBrowJointB		= 0x0A908,
		HDFaceRightUpperCheekJoint	= 0x0A909,
		HDFaceRightUpperLipJoint	= 0x0A90A,
		HDFaceRightLipCornerJoint	= 0x0A90B,
		HDFaceRightLowCheekJoint	= 0x0A90C,
		HDFaceCentralJawJoint		= 0x0A913,
		HDFaceRightLowerLipJoint	= 0x0A914,
		HDFaceLeftLowerLipJoint		= 0x0A915,
		HDFaceTogueJointA			= 0x0A8F5,
		HDFaceTogueJointB			= 0x0A8F4,
		HDFaceCentralJawPoint		= 0x0C944,
		HDFaceRightLowerLipPoint	= 0x0C947,
		HDFaceLeftLowerLipPoint		= 0x0C948,
		HDFaceLeftUpperLipPoint		= 0x0C946,
		HDFaceRightUpperLipPoint	= 0x0C945,

		Extra1					= 0x0B064,
		Extra2					= 0x0B065,
		Extra3					= 0x0B066,
		Unknown					= -1
	}
  public enum Gender {
		
		Male,
		Female,
	}
  public enum CursorType {
		Arrow,
		UpDown,
		LeftRight,
		TopLeftToBottomRight,
		TopRightToBottomLeft,
	}
  public enum Weather {
		ExtraSunny,
		Sunny,
		SunnyAndWindy,
		Cloudy,
		Raining,
		Drizzle,
		Foggy,
		ThunderStorm,
		ExtraSunny2,
		SunnyAndWindy2,
	}
  public enum PickupType {
		None = 0,
		Weapon = 22,
	}
  public enum RadioStation {
		VIBE,
		LibertyRock,
		JAZZ,
		MASSIVE,
		K109,
		WKKT,
		LCHC,
		TheJourney,
		FUSION,
		BEAT,
		RadioBroker,
		Vladivostok,
		PLR,
		SanJuanSounds,
		ElectroChoc,
		Classics,
		IF99,
		TUFF,
		IndependanceFM,
		Integrity
	}
  public enum Weapon {
		None = -1,
		Unarmed = 0,
		Melee_BaseballBat = 1,
		Melee_PoolCue = 2,
		Melee_Knife = 3,
		Thrown_Grenade = 4,
		Thrown_Molotov = 5,
		Misc_Rocket = 6,
		Handgun_Glock = 7,
		Misc_Unused0 = 8,
		Handgun_DesertEagle = 9,
		Shotgun_Basic = 10,
		Shotgun_Baretta = 11,
		SMG_Uzi = 12,
		SMG_MP5 = 13,
		Rifle_AK47 = 14,
		Rifle_M4 = 15,
		SniperRifle_Basic = 16,
		SniperRifle_M40A1 = 17,
		Heavy_RocketLauncher = 18,

		Heavy_FlameThrower = 19,
		Heavy_Minigun = 20,
		Episodic_01 = 21,
		Episodic_02 = 22,
		Episodic_03 = 23,
		Episodic_04 = 24,
		Episodic_05 = 25,
		Episodic_06 = 26,
		Episodic_07 = 27,
		Episodic_08 = 28,
		Episodic_09 = 29,
		Episodic_10 = 30,
		Episodic_11 = 31,
		Episodic_12 = 32,
		Episodic_13 = 33,
		Episodic_14 = 34,
		Episodic_15 = 35,
		Episodic_16 = 36,
		Episodic_17 = 37,
		Episodic_18 = 38,
		Episodic_19 = 39,
		Episodic_20 = 40,
		Episodic_21 = 41,
		Episodic_22 = 42,
		Episodic_23 = 43,
		Episodic_24 = 44,
		Misc_Camera = 45,
		Misc_Object = 46,
		Misc_LastWeaponType = 47,
		Misc_Armor = 48,
		Misc_RammedByCar = 49,
		Misc_RunOverByCar = 50,
		Misc_Explosion = 51,
		Misc_UziDriveby = 52,
		Misc_Drowning = 53,
		Misc_Fall = 54,
		Misc_Unidentified = 55,
		Misc_AnyMelee = 56,
		Misc_AnyWeapon = 57,

		TBOGT_GrenadeLauncher = 21,
		TBOGT_Pistol44 = 29,
		TBOGT_ExplosiveShotgun = 30,
		TBOGT_NormalShotgun = 31,
		TBOGT_AssaultSMG = 32,
		TBOGT_GoldenSMG = 33,
		TBOGT_AdvancedMG = 34,
		TBOGT_AdvancedSniper = 35,
		TBOGT_StickyBomb = 36,
		TBOGT_Parachute = 41,

		TLAD_GrenadeLauncher = 21,
		TLAD_AssaultShotgun = 22,
		TLAD_Poolcue = 24,
		TLAD_SawedOffShotgun = 26,
		TLAD_Automatic9mm = 27,
		TLAD_PipeBomb = 28,
	}
  public enum WeaponSlot {
		Unarmed,
		Melee,
		Handgun,
		Shotgun,
		SMG,
		Rifle,
		Sniper,
		Heavy,
		Thrown,
		Special,
		Gift,
		Parachute,
		DetonatorUnknown
	}
  public enum VehicleDoor {
		LeftFront,
		RightFront,
		LeftRear,
		RightRear,
		Hood,
		Trunk,
	}
  public enum DoorLock {
		None = 0,
		CanOpenFromInside = 3,
		ImpossibleToOpen = 4,
	}
  public enum DrivingStyle {
		Normal = 0,					
		IgnoreLightsAndLanes = 1,	
		IgnoreStreets = 2,			
		IgnoreLights = 3,			
	}
  public enum VehicleSeat {
		None = -3,
		AnyPassengerSeat = -2,
		Driver = -1,
		RightFront = 0,
		LeftRear = 1,
		RightRear = 2,
	}
  public enum VehicleWindow {
		LeftFront,
		RightFront,
		LeftRear,
		RightRear,
		Front,
		Rear
	}
  public enum VehicleWheel {
		
		
		
		FrontLeft = 0,
		
		
		
		FrontRight = 1,
		
		
		
		CenterLeft = 2,
		
		
		
		CenterRight = 3,
		
		
		
		RearLeft = 4,
		
		
		
		RearRight = 5,
	}
  [System.Flags] public enum VehicleType {
		None       = 0,
		Unknown_1  = 1,
		Unknown_2  = 2,
		Unknown_3  = 4,
		Unknown_4  = 8,
		Unknown_5  = 16,
		Unknown_6  = 32,
		Unknown_7  = 64,
		Unknown_8  = 128,

		AllCivil   = 64 | 4 | 2,
		All        = 255,
	}
  public enum PedComponent {	
		Head,		      
		UpperBody,   	
		LowerBody,	   
		Bags,				
		Hand,		      
		Feet,				
		Jacket,			
		Hair,				
		Unknown_SUS2,	
		Teeth,	      
		Face,				
	}
  public enum PedProp {
		UNKNOWN_0,
		UNKNOWN_1,
	}
  public enum PedFlag {
		none,
		bowling,
		pool,
		basketball,
		drivespoorcar,
		drivesaveragecar,
		drivesrichcar,
		drivesbigcar,
		drivesmotorcycle,
		drivesboat,
		onfoot,
		argue,
		smoker,
		phoneuser,
		buydrugs,
		givebummoney,
		insultbum,
		replytoho,
		taketaxi,
		watchfight,
		late,
		softjack,
		murdershakefist,
		murdercallpolice,
		murderrunaway,
		murderattack,
		taxidriver,
		policeofficer,
		swat,
		fbi,
		dea,
		csi,
		paramedic,
		fireman,
		prostitute,
		pimp,
		bum,
		cancarryweapons,
		likesart,
		dislikesart,
		tourist,
		office,
		gardening,
		jewish,
		criminal,
	}
  public enum BlipColor {
		White = 0,
		DarkRed = 1,
		DarkGreen = 2,
		Cyan = 3,
		Grey = 4,
		Yellow = 5,
		Orange = 6,
		Purple = 7,
		Green = 8,
		Red = 9,
		LightRed = 10,
		LightOrange = 11,
		DarkTurquoise = 12,
		Turquoise = 13,
		LightYellow = 14,
		
	}
  public enum BlipDisplay {
		Hidden = 0,
		ArrowOnly = 1,
		MapOnly = 2,
		ArrowAndMap = 4,
	}
  public enum BlipIcon {
		Misc_Destination,
		Misc_Destination1,
		Misc_Destination2,
		Misc_Objective,
		Misc_Objective4,
		Misc_Objective5,
		Misc_Player,
		Misc_North,
		Misc_Waypoint,
		Weapon_Pistol,
		Weapon_Shotgun,
		Weapon_SMG,
		Weapon_Rifle,
		Weapon_Rocket,
		Weapon_Grenade,
		Weapon_Molotov,
		Weapon_Sniper,
		Weapon_BaseballBat,
		Weapon_Knife,
		Pickup_Health,
		Pickup_Armor,
		Building_BurgerShot,
		Building_CluckinBell,
		Person_Vlad,
		Building_Internet,
		Person_Manny,
		Person_LittleJacob,
		Person_Roman,
		Person_Faustin,
		Building_Safehouse,
		Misc_TaxiRank,
		Person_Bernie,
		Person_Brucie,
		Person_Unknown,
		Person_Dwayne,
		Person_Elizabeta,
		Person_Gambetti,
		Person_JimmyPegorino,
		Person_Derrick,
		Person_Francis,
		Person_Gerry,
		Person_Katie,
		Person_Packie,
		Person_PhilBell,
		Person_PlayboyX,
		Person_RayBoccino,
		Misc_8BALL,
		Activity_Bar,
		Activity_BoatTour,
		Activity_Bowling,
		Building_ClothShop,
		Activity_Club,
		Activity_Darts,
		Person_Dwayne_Red,
		Activity_Date,
		Person_PlayboyX_Red,
		Activity_HeliTour,
		Activity_Restaurant,
		Building_TrainStation,
		Building_WeaponShop,
		Building_PoliceStation,
		Building_FireStation,
		Building_Hospital,
		Person_Male,
		Person_Female,
		Misc_FinishLine,
		Activity_StripClub,
		Misc_ConsoleGame,
		Misc_CopCar,
		Person_Dimitri,
		Activity_ComedyClub,
		Activity_CabaretClub,
		Misc_Ransom,
		Misc_CopHeli,
		Person_Michelle,
		Building_PayNSpray,
		Person_Assassin,
		Misc_Revenge,	
		Misc_Deal,
		Building_Garage,
		Person_Lawyer,
		Misc_Trophy,
		Misc_MultiplayerTutorial,
		Building_TrainStation3,
		Building_TrainStation8,
		Building_TrainStationA,
		Building_TrainStationB,
		Building_TrainStationC,
		Building_TrainStationE,
		Building_TrainStationJ,
		Building_TrainStationK,
		Building_CarWash,
		Person_UnitedLibertyPaper,
		Misc_Boss,
		Misc_Base	
	}
  public enum BlipType {
		Vehicle = 1,
		Ped = 2,		
		Object = 3,
		Coordinate = 4,
		Contact = 5,			
		Pickup = 6,
		Unknown = 7,
		Pickup2 = 8,
		
	}
  public enum GameEpisode {
		
		
		
		GTAIV = 0,
		
		
		
		TLAD = 1,
		
		
		
		TBOGT = 2,
	}
  public enum GameKey {
		Sprint = 1,
		Jump = 2,
		EnterCar = 3,
		Attack = 4,
		LookBehind  = 7,
		NextWeapon = 8,
		LastWeapon = 9,

		Crouch = 20,
		Phone = 21,
		Action = 23,
		SeekCover = 28,
		Reload = 29,

		SoundHorn = 54,

		Esc = 61,

		NavDown = 64,
		NavUp = 65,
		NavLeft = 66,
		NavRight = 67,
		NavLeave = 76,
		NavEnter = 77,
		NavBack = 78,

		RadarZoom = 86,
		Aim = 87,

		
		
		
		

		MoveForward = 1090,
		MoveBackward = 1091,
		MoveLeft = 1092,
		MoveRight = 1093,
	}
  [System.Flags] public enum GameKeyDirection {
		None = 0,
		Forward = 1,
		Backwards = 2,
		Left = 4,
		Right = 8,
		ForwardLeft = Forward | Left,
		ForwardRight = Forward | Right,
		BackwardsLeft = Backwards | Left,
		BackwardsRight = Backwards | Right,
	}
  public enum PedType {
		CivMale,
		CivFemale,
		Cop,
		AlbanianGang,
		AngelsOfDeath,
		TheLost,
		ItalianMafia,
		RussianMob,
		Gang_RussianGang,
		Gang_IrishGang,
		Gang_Jamaican,
		Gang_AfricanAmerican,
		Gang_Korean,
		Gang_ChineseJapanese,
		Gang_PuertoRican,
		Dealer,     
		Paramedic,
		Fireman,
		Criminal,   
		Bum,        
		Prostitute, 
	}
  public enum RelationshipGroup {
		Player,
		Civillian_Male,
		Civillian_Female,
		Cop,
		Gang_Albanian,
		Gang_Biker1,
		Gang_Biker2,
		Gang_Italian,
		Gang_Russian1,
		Gang_Russian2,
		Gang_Irish,
		Gang_Jamaican,
		Gang_AfricanAmerican,
		Gang_Korean,
		Gang_ChineseJapanese,
		Gang_PuertoRican,
		Dealer,
		Medic,
		Fireman,
		Criminal,
		Bum,
		Prostitute,
		Special,
		Mission_1,
		Mission_2,
		Mission_3,
		Mission_4,
		Mission_5,
		Mission_6,
		Mission_7,
		Mission_8,
		NetworkPlayer_01,
		NetworkPlayer_02,
		NetworkPlayer_03,
		NetworkPlayer_04,
		NetworkPlayer_05,
		NetworkPlayer_06,
		NetworkPlayer_07,
		NetworkPlayer_08,
		NetworkPlayer_09,
		NetworkPlayer_10,
		NetworkPlayer_11,
		NetworkPlayer_12,
		NetworkPlayer_13,
		NetworkPlayer_14,
		NetworkPlayer_15,
		NetworkPlayer_16,
		NetworkPlayer_17,
		NetworkPlayer_18,
		NetworkPlayer_19,
		NetworkPlayer_20,
		NetworkPlayer_21,
		NetworkPlayer_22,
		NetworkPlayer_23,
		NetworkPlayer_24,
		NetworkPlayer_25,
		NetworkPlayer_26,
		NetworkPlayer_27,
		NetworkPlayer_28,
		NetworkPlayer_29,
		NetworkPlayer_30,
		NetworkPlayer_31,
		NetworkPlayer_32,
		NetworkTeam_1,
		NetworkTeam_2,
		NetworkTeam_3,
		NetworkTeam_4,
		NetworkTeam_5,
		NetworkTeam_6,
		NetworkTeam_7,
		NetworkTeam_8,
	}
  public enum Relationship {
		Hate = 5,
		Dislike = 4,
		Neutral = 3,   
		Like = 2,
		Respect = 1,
		Companion = 0, 
	}
  public enum IntegerStatistic {
		MISSIONS_PASSED = 253,									
		MISSIONS_FAILED = 254,									
		MISSIONS_ATTEMPTED = 255,								
		REPLAYS_USED = 256,									
		PEOPLE_KILLED = 257,									
		NUMBER_OF_TAXI_FARES_COMPLETED = 258,					
		TIMES_CHEATED = 259,									
		DAYS_PASSED = 260,										
		TIMES_DIED = 261,										
		PEOPLE_RUN_DOWN = 262,									
		FLIPS_DONE_IN_A_VEHICLE = 264,							
		MOST_VEHICLE_AIR_SPINS = 265,							
		AIR_LAUNCHES = 266,									
		HELICOPTER_TOURS_TAKEN = 267,							
		TAXIS_HAILED = 268,									
		STUNT_JUMPS_FOUND = 269,								
		STUNT_JUMPS_COMPLETED = 270,							
		KILLS_SINCE_LAST_SAVE = 271,							
		FIRES_STARTED = 272,									
		CRIMINALS_KILLED = 273,								
		CARS_STOLEN = 274,										
		BIKES_STOLEN = 275,									
		BOATS_STOLEN = 276,									
		HELICOPTERS_STOLEN = 277,								
		STARS_ATTAINED = 278,									
		STARS_EVADED = 279,									
		VEHICLES_EXPORTED = 280,								
		NUMBER_OF_BRIDGES_FLOWN_UNDER = 281,					
		PAY_N_SPRAY_VISITS = 282,								
		TIMES_GOT_DRUNK = 283,									
		DRUG_PACKAGES_DELIVERED = 284,							
		CARS_SOLD_TO_STEVIE = 285,								
		RANDOM_CHARACTERS_MET = 286,							
		BULLETS_FIRED = 287,									
		BULLETS_HIT = 288,										
		KILLS_BY_HEADSHOTS = 289,								
		MELEE_KILLS = 290,										
		ARMED_KILLS = 291,										
		SUCCESSFUL_COUNTERS = 292,								
		NUMBER_OF_EXPLOSIONS = 293,							
		CARS_EXPLODED = 294,									
		BIKES_EXPLODED = 295,									
		BOATS_EXPLODED = 296,									
		HELICOPTERS_EXPLODED = 297,							
		TIRES_POPPED_BY_GUNSHOT = 298,							
		WEAPONS_PICKED_UP = 299,								
		TEXTS_RECEIVED = 300,									
		CALLS_MADE_FROM_PHONE = 301,							
		CALLS_RECEIVED_ON_PHONE = 302,							
		PROSTITUTE_VISITS = 303,								
		TRAMPS_GIVEN_MONEY_TO = 304,							
		EMAILS_SENT = 305,										
		MEALS_EATEN = 306,										
		HOTDOGS_EATEN = 307,									
		BURGERS_EATEN = 308,									
		NUTS_EATEN = 309,										
		BINOCULARS_USED = 310,									
		PLAYER_DIED_BY_MELEE = 311,							
		PLAYER_SHOT_TO_DEATH = 312,							
		PLAYER_WAS_BLOWN_UP = 313,								
		PLAYER_WAS_ROADKILL = 314,								
		SCORED_WITH_GIRL = 315,								
		POOL_WINS = 316,										
		POOL_DEFEATS = 317,									
		POOL_CLEARANCES_FROM_BREAK = 318,						
		DARTS_WINS = 319,										
		DARTS_DEFEATS = 320,									
		DARTS_180S_HIT = 321,									
		DARTS_BULLSEYE = 322,									
		DARTS_SHORTEST_CHECK_OUT = 323,						
		BOWLING_HIGH_SCORE = 324,								
		BOWLING_WINS = 325,									
		BOWLING_DRAWS = 326,									
		BOWLING_DEFEATS = 327,									
		BOWLING_SPARES = 328,									
		BOWLING_PERFECTS = 329,								
		BOWLING_STRIKES = 330,									
		NUMBER_OF_RACES_LOST = 331,							
		NUMBER_OF_RACES_WON = 332,								
		SOUTH_BROKER_WINS = 333,								
		SOUTH_BROKER_RACES = 334,								
		AIRPORT_RUN_WINS = 335,								
		AIRPORT_RUN_RACES = 336,								
		DUKES_BOULEVARD_WINS = 337,							
		DUKES_BOULEVARD_RACES = 338,							
		SOUTH_ALGONQUIN_WINS = 339,							
		SOUTH_ALGONQUIN_RACES = 340,							
		STAR_JUNCTION_WINS = 341,								
		STAR_JUNCTION_RACES = 342,								
		ROAD_TO_BOHAN_WINS = 343,								
		ROAD_TO_BOHAN_RACES = 344,								
		NORTH_ALDERNEY_WINS = 345,								
		NORTH_ALDERNEY_RACES = 346,							
		ELEVATED_WINS = 347,									
		ELEVATED_RACES = 348,									
		SOUTH_ALDERNEY_WINS = 349,								
		SOUTH_ALDERNEY_RACES = 350,							
		QUB3D_HIGH_SCORE = 351,								
		BOATING_DESTINATIONS = 352,							
		HELI_RIDE_DESTINATIONS = 353,							
		ACTIVITIES_WITH_ROMAN = 354,							
		ACTIVITIES_WITH_JACOB = 355,							
		ACTIVITIES_WITH_BRUCIE = 356,							
		ACTIVITIES_WITH_DWAYNE = 357,							
		ACTIVITIES_WITH_PACKIE = 358,							
		VIGILANTE_LEVELS_DONE = 359,							
		MOST_WANTED_COMPLETED = 360,							
		PIGEONS_EXTERMINATED = 361,							
		FIRST_AID_COLLECTED = 362,								
		ISLANDS_UNLOCKED = 363,								
		TOTAL_DATES = 364,										
		SUCCESSFUL_DATES = 365,								
		BAD_DATES = 366,										
		GIRLS_DUMPED = 367,									
		EMAILS_RECEIVED = 368,									
		PHOTOS_TAKEN = 369,									
		MOCAP_CUTSCENES_SKIPPED = 370,							
		MOCAP_CUTSCENES_WATCHED = 371,							
		CUTSCENES_SKIPPED = 372,								
		CUTSCENES_WATCHED = 373,								
		SODA_DRUNK = 374,										
		KILLS_WITH_UNARMED = 375,								
		KILLS_WITH_BASEBALL_BAT = 376,							
		KILLS_WITH_POOLCUE = 376,								
		KILLS_WITH_KNIFE = 378,								
		KILLS_WITH_GRENADE = 379,								
		KILLS_WITH_MOLOTOV = 380,								
		KILLS_WITH_ROCKET = 381,								
		KILLS_WITH_PISTOL = 382,								
		KILLS_WITH_COMBAT_PISTOL = 383,						
		KILLS_WITH_PUMP_SHOTGUN = 384,							
		KILLS_WITH_COMBAT_SHOTGUN = 385,						
		KILLS_WITH_MICRO_SMG = 386,							
		KILLS_WITH_SMG = 387,									
		KILLS_WITH_ASSAULT_RIFLE = 388,						
		KILLS_WITH_CARBINE_RIFLE = 389,						
		KILLS_WITH_COMBAT_SNIPER = 390,						
		KILLS_WITH_SNIPER_RIFLE = 391,							
		KILLS_WITH_RPG = 392,									
		KILLS_WITH_FLAME_THROWER = 393,						
		KILLS_WITH_MINIGUN = 394,								
		KILLS_WITH_EPISODIC_1 = 395,							
		KILLS_WITH_EPISODIC_2 = 396,							
		KILLS_WITH_EPISODIC_3 = 397,							
		KILLS_WITH_EPISODIC_4 = 398,							
		KILLS_WITH_EPISODIC_5 = 399,							
		KILLS_WITH_EPISODIC_6 = 400,							
		KILLS_WITH_EPISODIC_7 = 401,							
		KILLS_WITH_EPISODIC_8 = 402,							
		KILLS_WITH_EPISODIC_9 = 403,							
		KILLS_WITH_EPISODIC_10 = 404,							
		KILLS_WITH_EPISODIC_11 = 405,							
		KILLS_WITH_EPISODIC_12 = 406,							
		KILLS_WITH_EPISODIC_13 = 407,							
		KILLS_WITH_EPISODIC_14 = 408,							
		KILLS_WITH_EPISODIC_15 = 409,							
		KILLS_WITH_EPISODIC_16 = 410,							
		KILLS_WITH_EPISODIC_17 = 411,							
		KILLS_WITH_EPISODIC_18 = 412,							
		KILLS_WITH_EPISODIC_19 = 413,							
		KILLS_WITH_EPISODIC_20 = 414,							
		KILLS_WITH_EPISODIC_21 = 415,							
		KILLS_WITH_EPISODIC_22 = 416,							
		KILLS_WITH_EPISODIC_23 = 417,							
		KILLS_WITH_EPISODIC_24 = 418,							
		TIMES_BUSTED = 419,									
		SAVES_MADE = 420,										
		TOTAL_LEGITIMATE_KILLS = 421,							
		FLYING_SKILL = 422,									
		PROGRESS_WITH_DENISE = 423,							
		PROGRESS_WITH_MICHELLE = 424,							
		PROGRESS_WITH_HELENA = 425,							
		PROGRESS_WITH_BARBARA = 426,							
		PROGRESS_WITH_KATIE = 427,								
		PROGRESS_WITH_MILLIE = 428,							
		PIMPING_LEVEL = 429,									
		RESPECT_MISSION = 430,									
		RESPECT_MISSION_TOTAL = 431,							
		KILLS_SINCE_LAST_CHECKPOINT = 432,						
		TOTAL_MISSIONS = 433,									
		ENERGY = 434,											
		ARMOR = 435,											
		DRIVING_SKILL = 436,									
		BIKE_SKILL = 437,										
		LUCK = 438,											
		CYCLE_SKILL = 439,										
		UNDERWATER_BREATH_STAMINA = 440,						
		CALORIES = 441,										
		PEOPLE_SAVED_IN_AN_AMBULANCE = 442,					
		CRIMINALS_KILLED_ON_VIGILANTE_MISSION = 443,			
		HIGHEST_PARAMEDIC_MISSION_LEVEL = 444,					
		HIGHEST_FIREFIGHTER_MISSION_LEVEL = 445,				
		TOTAL_FIRES_EXTINGUISHED = 446,						
		KGS_OF_EXPLOSIVES_USED = 447,							
		NUMBER_OF_POLICE_BRIBES = 448,							
		FIRES_STARTED_INT = 449,								
		HIGHEST_NUMBER_OF_PEDS_KILLED_IN_ONE_SPREE = 450,						
		HIGHEST_NUMBER_OF_COPS_KILLED_IN_ONE_SPREE = 451,						
		HIGHEST_NUMBER_OF_VEHICLES_DESTROYED_IN_ONE_SPREE = 452,				
		HIGHEST_NUMBER_OF_COP_CARS_DESTROYED_IN_ONE_SPREE = 453,				
		HIGHEST_NUMBER_OF_PED_KILLS_ON_SPREE = 454,							
		HIGHEST_NUMBER_OF_POLICE_KILLS_ON_SPREE = 455,							
		HIGHEST_NUMBER_OF_CIVILIAN_VEHICLES_DESTROYED_ON_SPREE = 456,			
		HIGHEST_NUMBER_OF_COP_VEHICLES_DESTROYED_ON_SPREE = 457,				
		HIGHEST_NUMBER_OF_TANKS_DESTROYED_ON_SPREE = 458,						
		RAMPAGES_ATTEMPTED = 459,								
		RAMPAGES_PASSED = 460,									
		PEOPLE_WASTED_BY_OTHERS = 461,							
		NUMBER_OF_VEHICLES_IMPORTED = 462,						
		GANG_MEMBERS_RECRUITED = 463,							
		ENEMY_GANG_MEMBERS_KILLED = 464,						
		FRIENDLY_GANG_MEMBERS_KILLED = 465,					
		RECRUITED_GANG_MEMBERS_KILLED = 466,					
		TIME_SPENT_LOOKING_THROUGH_TELESCOPE = 467,			
		PLANES_EXPLODED = 468,									
		NUMBER_OF_EXOTIC_EXPORTS_DONE = 469,					
		ADDICTION_LEVEL = 473,									
		FAVORITE_RADIO_STATION = 474,							
		LEAST_FAVORITE_STATION = 475,							
		FAVORITE_TRANSPORT = 476,								
		FAVORITE_CAR = 477,									
		FAVORITE_BIKE = 478,									
		FAVORITE_BOAT = 479,									
		FAVORITE_HELICOPTER = 480,								
		MILES_TRAVELLED = 481,									
		PLAYER_IMAGE = 482,									
		FAVORITE_CAR_COLOR = 483,								
		TOP_VEHICLE_SPEED = 484,								
		FAVORITE_ACTIVITY = 486,								
		NIKO_AND_ROMAN_HANGOUT = 487,							
		NIKO_AND_JACOB_HANGOUT = 488,							
		NIKO_AND_BRUCIE_HANGOUT = 489,							
		NIKO_AND_DWAYNE_HANGOUT = 490,							
		NIKO_AND_PACKIE_HANGOUT = 491,							
		FAVORITE_SHOP = 492,									
		FAVORITE_INTERNET_SITE = 493,							
		LAST_MISSION_NAME = 494,								
		VEHICLES_BLOWN_UP = 500,								
		HEALTH = 501,											
		GANG_MEMBER_COUNT = 502,								
	}
  public enum FloatStatistic {
		GAME_PROGRESS = 0,										
		ROMAN_LIKE = 1,										
		ROMAN_RESPECT = 2,										
		ROMAN_MISSION_PROGRESS = 3,							
		VLAD_MISSION_PROGRESS = 4,								
		JACOB_LIKE = 5,										
		JACOB_RESPECT = 6,										
		JACOB_MISSION_PROGRESS = 7,							
		FAUSTIN_MISSION_PROGRESS = 8,							
		MANNY_MISSION_PROGRESS = 9,							
		ELIZABETA_MISSION_PROGRESS = 10,						
		DWAYNE_LIKE = 11,										
		DWAYNE_RESPECT = 12,									
		DWAYNE_MISSION_PROGRESS = 13,							
		BRUCIE_LIKE = 14,										
		BRUCIE_RESPECT = 15,									
		BRUCIE_MISSION_PROGRESS = 16,							
		PLAYBOY_MISSION_PROGRESS = 17,							
		FRANCIS_MISSION_PROGRESS = 18,							
		ULPC_MISSION_PROGRESS = 19,							
		PACKIE_LIKE = 20,										
		PACKIE_RESPECT = 21,									
		PACKIE_MISSION_PROGRESS = 22,							
		RAY_MISSION_PROGRESS = 23,								
		GERRY_MISSION_PROGRESS = 24,							
		DERRICK_MISSION_PROGRESS = 25,							
		BERNIE_MISSION_PROGRESS = 26,							
		BELL_MISSION_PROGRESS = 27,							
		GAMBETTI_MISSION_PROGRESS = 28,						
		JIMMY_MISSION_PROGRESS = 29,							
		CARMEN_ORTIZ_FONDNESS = 30,							
		CARMEN_TRUST = 31,										
		ALEX_CHILTON_FONDNESS = 32,							
		ALEX_TRUST = 33,										
		KIKI_JENKINS_FONDNESS = 34,							
		KIKI_TRUST = 35,										
		MICHELLE_FONDNESS = 36,								
		MICHELLE_TRUST = 37,									
		KATE_FONDNESS = 38,									
		KATE_TRUST = 39,										
		SHOOTING_ACCURACY = 40,								
		KILLS_PERCENT_IN_FREE_AIM = 41,						
		BIKE_OR_CAR_AVERAGE_SPEED = 42,						
		PLAYING_TIME = 44,										
		LONGEST_COP_CHASE_TIME = 45,							
		TIME_WANTED_ON_6_STARS = 46,							
		LAST_COP_CHASE_TIME = 47,								
		TIME_SPENT_IN_THE_WATER = 49,							
		TIME_SPENT_SHOPPING = 50,								
		TIME_SPENT_IN_COVER = 51,								
		POOL_PLAYED_TIME = 52,									
		DARTS_TIME_PLAYED = 53,								
		BOWLING_TIME_PLAYED = 54,								
		TOTAL_RACE_TIME = 55,									
		SOUTH_BROKER_RECORD = 56,								
		AIRPORT_RUN_RECORD = 57,								
		DUKES_BOULEVARD_RECORD = 58,							
		SOUTH_ALGONQUIN_RECORD = 59,							
		STAR_JUNCTION_RECORD = 60,								
		ROAD_TO_BOHAN_RECORD = 61,								
		NORTH_ALDERNEY_RECORD = 62,							
		ELEVATED_RECORD = 63,									
		SOUTH_ALDERNEY_RECORD = 64,							
		QUB3D_TIME_PLAYED = 65,								
		BOATING_TIME = 66,										
		HELI_RIDE_TIME = 67,									
		TIME_SPENT_ON_INTERNET = 68,							
		TIME_SPENT_CALLING = 69,								
		TIME_SPENT_WALKING = 70,								
		TIME_SPENT_DRIVING_CAR = 71,							
		TIME_SPENT_DRIVING_HELI = 72,							
		TIME_SPENT_DRIVING_BIKE = 73,							
		TIME_SPENT_DRIVING_BOAT = 74,							
		TIME_SPENT_SWIMING = 75,								
		MILES_BY_HELICOPTER = 76,								
		MILES_BY_CAR = 77,										
		MILES_BY_BIKE = 78,									
		MILES_BY_BOAT = 79,									
		MILES_ON_FOOT = 80,									
		MILES_SWAM = 81,										
		LONGEST_2WHEEL_STUNT = 82,								
		LONGEST_BIKE_STOPPIE = 83,								
		LONGEST_BIKE_WHEELIE = 84,								
		MILES_BY_TRAIN = 85,									
		MILES_AS_TAXI_PASSENGER = 86,							
		FARTHEST_JUMP_DISTANCE = 87,							
		HIGHEST_JUMP_REACHED = 88,								
		LONGEST_FREE_FALL = 89,								
		SPENT_ON_PAY_N_SPRAY = 90,								
		SPENT_ON_DATES = 91,									
		SPENT_BUYING_CLOTHES = 92,								
		MONEY_FROM_MISSIONS = 93,								
		SPENT_IN_BARS_AND_CLUBS = 94,							
		SPENT_ON_PROSTITUTES = 95,								
		SPENT_IN_STRIP_CLUBS = 96,								
		SPENT_ON_FOOD = 97,									
		SPENT_ON_TAXIS = 98,									
		MONEY_LOST_ON_STREET_RACES = 99,						
		MONEY_FROM_VIGILANTE = 100,								
		SPENT_ON_COP_BRIDES = 101,								
		SPENT_ON_HEALTH_CARE = 102,							
		GIVEN_TO_TRAMPS = 103,									
		SPENT_ON_VENDORS = 104,								
		SPENT_ON_BINOCULARS = 105,								
		SPENT_IN_GUN_SHOP = 106,								
		MOST_SPENT_ON_A_DATE = 107,							
		CURRENT_MONEY = 108,									
		MADE_FROM_STREET_RACES = 109,							
		TOTAL_PROGRESS = 110,									
		LONGEST_STOPPIE_TIME = 111,							
		LONGEST_WHEELIE_TIME = 112,							
		LONGEST_2WHEEL_TIME = 113,								
		FLIGHT_TIME = 114,										
		RESPECT_TOTAL = 115,									
		MONEY_FROM_USJS = 116,							
		PICKED_UP_ON_STREET = 117,								
		LONGEST_NON_STOP_GAME = 118,							
		MONEY_FROM_VEHICLE_THEFTS = 119,						
		MONEY_FROM_RANDOM_PEDS = 120,							
	}
  public enum ShootMode {
		AimOnly = 0,
		SingleShot = 1,
		SingleShotKeepAim = 2,
		Burst = 3,
		Continuous = 4,
		
	}
  public enum FormStartPosition {
		Random,
		CenterScreen,
		Fixed,
	}
  public enum GameVersion: uint {
		UnknownVersion = 0,
		v1000 = 0x01000000,
		v1010 = 0x01000100,
		v1020 = 0x01000200,
		v1030 = 0x01000300,
		v1040 = 0x01000400,
		v1050 = 0x01000004,
		v1060 = 0x01000600,
		v1070 = 0x01000700,
		v1110 = 0x01010100, 
		v1120 = 0x01010200, 
		v1259 = 0x0102003B,
	}
  public enum cppHookVersion: uint {
		UnknownVersion = 0,
		v0_4_0 = 0x0400, 
		v0_5_1 = 0x0510, 
	}
  public enum ScriptEvent {
		ConsoleCommand,
		KeyDown,
		KeyUp,
		MouseDown,
		MouseUp,
		PhoneNumberDialed,
		ScriptCommand,
	}
  public enum RemoteEvent {
		NativeCall,
		NativeInvoke,
		DisplayText,
		GetValidPedHandles,
		GetValidVehicleHandles,
		GetValidObjectHandles,
		ConsoleEvent,
		SetMouseEnabled,
		TryToDisableMouse,
		GetGlobalInteger,
		GetGlobalFloat,
		GetVehicleRPM,

		AddNewDirect3DObject, 

		DRAWING_EVENTS = 10000,
		DrawPolygons = 10002,
		DrawString = 10003,
		
		
	}
  public enum RemoteProcessingTask {
		TeleportTo,
		Spawn,
		PrintScriptHelp,
	}
}
namespace GTA.@base {
  public abstract partial class Object : iBaseObject {
    public event EventHandler CeasedToExist;
    private bool bExists;
    private static int sUID = 1;
    private int pUID;
    private int pLastExistsCheck;
    protected virtual void OnCeasedToExist(EventArgs e) {
			CeasedToExist(this, e);
		}
    internal virtual bool InternalCheckExists() {
			return true;
		}
    internal int UID { get { return pUID; } }
    internal void SetExistsFalse() {
			bExists = false;
		}
    internal void ResetExists() {
			bExists = true;
			pLastExistsCheck = -1;
		}
    internal void ForceNextExistsCheck() {
			pLastExistsCheck = -1;
		}
    internal bool ExistsForced() {
			pLastExistsCheck = -1;
			return Exists();
		}
    public Object() {
			bExists = true;
			pUID = sUID++;
			pLastExistsCheck = -1;
		}
    public virtual bool Exists() {
		if (!bExists) return false;
		if (pLastExistsCheck == RemoteScriptDomain.FrameNum) return true;
		pLastExistsCheck = RemoteScriptDomain.FrameNum;
		try {
			bExists = InternalCheckExists();
		} catch {
			bExists = false;
		}
		if (bExists) return true;
		OnCeasedToExist(EventArgs.Empty);
		;
		return false;
	}
  }
}
namespace GTA.@base {
  public abstract partial class HandleObject : GTA.@base.Object, GTA.@base.iHandleObject, System.IEquatable<HandleObject> {
    protected int pHandle;
    internal HandleObject(int Handle) {
			pHandle = Handle;
		}
    public virtual int Handle { get {
				return pHandle;
			} }
    private System.Object pMetadata;
    public virtual System.Object Metadata { get {
		if ((object)(pMetadata) == null) pMetadata = new GTA.value.DynamicMetadata(this, false);
		return pMetadata;
	} }
    public T GetMetadata<T>(string ValueName, bool Global) {
		if (Global) {
			return (T)(ContentCache.GetMetaData(pHandle,ValueName));
		} else {
			Script scr = RemoteScriptDomain.Instance.CurrentScript;
			if (object.ReferenceEquals(scr,null)) return default(T);
			return (T)(scr.GetMetaData(pHandle,ValueName));
		}
	}
    public T GetMetadata<T>(string ValueName) {
		Script scr = RemoteScriptDomain.Instance.CurrentScript;
		if (!object.ReferenceEquals(scr,null)) {
			if (scr.HasMetaData(pHandle,ValueName)) return (T)(scr.GetMetaData(pHandle,ValueName));
		}
		return (T)(ContentCache.GetMetaData(pHandle,ValueName));
	}
    public bool HasMetadata(string ValueName, bool Global) {
		if (Global) {
			return ContentCache.HasMetaData(pHandle,ValueName);
		} else {
			Script scr = RemoteScriptDomain.Instance.CurrentScript;
			if (object.ReferenceEquals(scr,null)) return false;
			return scr.HasMetaData(pHandle,ValueName);
		}
	}
    public bool HasMetadata(string ValueName) {
		Script scr = RemoteScriptDomain.Instance.CurrentScript;
		if (!object.ReferenceEquals(scr,null)) {
			if (scr.HasMetaData(pHandle,ValueName)) return true;
		}
		return ContentCache.HasMetaData(pHandle,ValueName);
	}
    public void SetMetadata<T>(string ValueName, bool Global, T Value) {
		if (Global) {
			ContentCache.SetMetaData(pHandle,ValueName,(object)Value);
		} else {
			Script scr = RemoteScriptDomain.Instance.CurrentScript;
			if (object.ReferenceEquals(scr,null)) return;
			scr.SetMetaData(pHandle,ValueName,(object)Value);
		}
	}
    public virtual bool Equals(@base.HandleObject obj) {
			if (Object.ReferenceEquals(obj,null)) return false;
			return (pHandle == obj.Handle);
		}
    public virtual bool Equals(@base.iHandleObject obj) {
			if (Object.ReferenceEquals(obj,null)) return false;
			return (pHandle == obj.Handle);
		}
    public static bool operator ==(HandleObject left, HandleObject right) {
			if (Object.ReferenceEquals(left,null)) return Object.ReferenceEquals(right,null);
			return left.Equals(right);
		}
    public static bool operator !=(HandleObject left, HandleObject right) {
			return !(left == right);
		}
    public override int GetHashCode() {
			return pHandle;
		}
  }
}
namespace GTA.@base {
  public abstract partial class BaseCollection<T> : System.Collections.Generic.IEnumerable<T> {
    protected virtual bool isReadOnly() {
			return false;
		}
    protected abstract void pAdd(T item);
    protected abstract void pInsert(int index, T item);
    protected abstract bool pRemove(T item);
    protected abstract void pRemoveAt(int index);
    protected abstract void pClear();
    protected virtual void pAddRange(System.Collections.Generic.IEnumerable<T> collection) {
			foreach (T item in collection) {
				pAdd(item);
			}
		}
    public abstract T this[int index] { get; set; }
    public abstract int Count { get; }
    public abstract bool Contains(T item);
    public abstract int IndexOf(T item);
    public abstract System.Collections.Generic.IEnumerator<T> GetEnumerator();
    public abstract void CopyTo(int Index, T[] TargetArray, int TargetIndex, int Count);
    public virtual void CopyTo(T[] Array, int ArrayIndex) {
			CopyTo(0, Array, ArrayIndex, Count);
		}
    public T[] ToArray() {
			T[] ary = new T[Count] ;
			CopyTo(0, ary, 0, Count);
			return ary;
		}
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() {
			return GetEnumerator();
		}
  }
  public abstract partial class ReadOnlyCollection<T> : BaseCollection<T> {
    protected System.Collections.Generic.List<T> pList;
    public ReadOnlyCollection() {
			pList = new System.Collections.Generic.List<T>();
		}
    protected override bool isReadOnly() {
			return true;
		}
    protected override void pAdd(T item) {
			pList.Add(item);
		}
    protected override void pInsert(int index, T item) {
			pList.Insert(index,item);
		}
    protected override bool pRemove(T item) {
			return pList.Remove(item);
		}
    protected override void pRemoveAt(int index) {
			pList.RemoveAt(index);
		}
    protected override void pClear() {
			pList.Clear();
		}
    public override T this[int index] { get {
				return pList[index];
			} set {
				pList[index] = value;
			} }
    public override int Count { get {
				return pList.Count;
			} }
    public override bool Contains(T item) {
			return pList.Contains(item);
		}
    public override int IndexOf(T item) {
			return pList.IndexOf(item);
		}
    public override void CopyTo(int Index, T[] TargetArray, int TargetIndex, int Count) {
			pList.CopyTo(Index, TargetArray, TargetIndex, Count);
		}
    public override System.Collections.Generic.IEnumerator<T> GetEnumerator() {
			return pList.GetEnumerator();
		}
  }
  public partial class Collection<T> : ReadOnlyCollection<T> {
    protected override bool isReadOnly() {
			return false;
		}
    public void Add(T item) {
			pAdd(item);
		}
    public void AddRange(System.Collections.Generic.IEnumerable<T> collection) {
			pAddRange(collection);
		}
    public void Insert(int index, T item) {
			pInsert(index,item);
		}
    public bool Remove(T item) {
			return pRemove(item);
		}
    public void RemoveAt(int index) {
			pRemoveAt(index);
		}
    public void Clear() {
			pClear();
		}
  }
}
namespace GTA {
  public partial class World {
    private World() { }
    private static int pBaseYear = 2003;
    private static int GetDayDiff(TimeSpan time) {
      if (time.Ticks >= 0) return time.Days;
	   int d = time.Days;
      time += new TimeSpan(-d, 0, 0, 0);
      if (time.Ticks < 0) return (d - 1);
      return d;
	}
    private static TimeSpan GetTimeOfDay(TimeSpan time) {
      if (time.Ticks >= 0) return new TimeSpan(time.Hours, time.Minutes, time.Seconds);
      TimeSpan tod = new TimeSpan(-time.Days + 1, 0, 0, 0);
      tod += time;
      return tod;
	}
    internal static float GetGroundZBelow(float x, float y, float z) {
		float resZ = z;
		Scripting.GetGroundZFor3DCoord(x, y, z, out resZ);
		
		return resZ;
	}
    internal static float GetGroundZAbove(float x, float y, float z) {
		if (z < 0.0f) z = 0.0f;
		float lastZ, resZ;
		for (int i = 0; i<=10; i++) {
			lastZ = z+(float)System.Math.Pow(2.0,(double)i);
			resZ = GetGroundZBelow(x, y, lastZ);
			if ((resZ < lastZ) && (resZ > z)) return resZ;
		}
		return z;
	}
    internal static float GetGroundZNext(float x, float y, float z) {
		if (z < 0.0f) z = 0.0f;
		float lastZ, resZ;
		for (int i = 0; i<=10; i++) {
			lastZ = z+(float)System.Math.Pow(2.0,(double)i);
			resZ = GetGroundZBelow(x, y, lastZ);
			if ((resZ < lastZ) && (resZ > 0.0f)) return resZ;
		}
		return z;
	}
    internal static void DrawCheckpoint(Vector3 Position, float Diameter, System.Drawing.Color Color) {
		Scripting.DrawCheckpointWithAlpha(Position.X, Position.Y, Position.Z, Diameter, Color.R, Color.G, Color.B, Color.A);
	}
    internal static void DrawLight(Vector3 Position, System.Drawing.Color Color, float Range, float Intensity) {
		Scripting.DrawLightWithRange(Position.X, Position.Y, Position.Z, Color.R, Color.G, Color.B, Range, Intensity);
	}
    internal static int[] GetValidPedHandles(GTA.Model Model) {
		if (!NetHook.isPrimary) {
			object res = NetHook.Raise(RemoteEvent.GetValidPedHandles, Model);
			if (((object)(res) == null) || (res.GetType() != typeof(int[]))) return new int[0] ;
			return (int[])res;
		}

		List<int> list = new List<int>();
		int[] handles = MemoryAccess.GetPedHandleList();
		int model = 0; int findmodel = Model.Hash; 

		for (int i = 0; i < handles.Length; i++) {
			if (Scripting.DoesCharExist(handles[i])) {
				model = 0;
				Scripting.GetCharModel(handles[i], out model);
				if ( (model != 0) && ((findmodel == 0) || (findmodel == model)) ) {
					list.Add(handles[i]);
				}
			}
		}

		return list.ToArray();
	}
    internal static int[] GetValidVehicleHandles(GTA.Model Model) {
		if (!NetHook.isPrimary) {
			object res = NetHook.Raise(RemoteEvent.GetValidVehicleHandles, Model);
			if (((object)(res) == null) || (res.GetType() != typeof(int[]))) return new int[0] ;
			return (int[])res;
		}

		List<int> list = new List<int>();
		int[] handles = MemoryAccess.GetVehicleHandleList();
		int model = 0; int findmodel = Model.Hash; 

		for (int i = 0; i < handles.Length; i++) {
			if (Scripting.DoesVehicleExist(handles[i])) {
				model = 0;
				Scripting.GetCarModel2(handles[i], out model);
				if ( (model != 0) && ((findmodel == 0) || (findmodel == model)) ) { 
					list.Add(handles[i]);
				}
			}
		}

		return list.ToArray();
	}
    internal static int[] GetValidObjectHandles(GTA.Model Model) {
		if (!NetHook.isPrimary) {
			object res = NetHook.Raise(RemoteEvent.GetValidObjectHandles, Model);
			if (((object)(res) == null) || (res.GetType() != typeof(int[]))) return new int[0] ;
			return (int[])res;
		}

		List<int> list = new List<int>();
		int[] handles = MemoryAccess.GetObjectHandleList();
		int model = 0; int findmodel = Model.Hash; 

		for (int i = 0; i < handles.Length; i++) {
			if (Scripting.DoesObjectExist(handles[i]))  {
				model = 0;
				Scripting.GetObjectModel2(handles[i], out model);
				if ( (model != 0) && ((findmodel == 0) || (findmodel == model)) ) { 
					list.Add(handles[i]);
				}
			}
		}
		return list.ToArray();
	}
    public static GTA.Weather Weather { get {
		int w;
		Scripting.GetCurrentWeather(out w);
		return (GTA.Weather)w;
	} set {
		Scripting.ForceWeather((int)value);
		
	} }
    public static TimeSpan CurrentDayTime { get {
		int h, m;
		Scripting.GetTimeOfDay(out h, out m);
		return new TimeSpan(h,m,0);
	} set {
		int d = GetDayDiff(value);
		if (d > 0) {
			for (int i = 0; i < d; i++) {
				Scripting.SetTimeOneDayForward();
			}
		} else if (d < 0) {
			for (int i = 0; i > d; i--) {
				Scripting.SetTimeOneDayBack();
			}
		}
		value = GetTimeOfDay(value);
		Scripting.SetTimeOfDay(value.Hours, value.Minutes);
	} }
    public static DateTime CurrentDate { get {
		int month, day, hour, minute;
		Scripting.GetTimeOfDay(out hour, out minute);
		Scripting.GetCurrentDate(out day, out month);
		return new DateTime(pBaseYear,month,day,hour,minute,0);
	} }
    public static float CarDensity { set {
		Scripting.SetCarDensityMultiplier(value);
	} }
    public static float PedDensity { set {
		Scripting.SetPedDensityMultiplier(value);
	} }
    public static bool GravityEnabled { set {
		Scripting.SetGravityOff(!value);
	} }
    public static void OneDayForward() {
		Scripting.SetTimeOneDayForward();
	}
    public static void LockDayTime(TimeSpan LockedTime) {
		if (LockedTime.Ticks < 0) return;
		Scripting.ForceTimeOfDay(LockedTime.Hours, LockedTime.Minutes);
	}
    public static void LockDayTime(int Hour, int Minute) {
		if ( (Hour < 0) || (Hour > 23)  ) return;
		if ( (Minute < 0) || (Minute > 59)  ) return;
		Scripting.ForceTimeOfDay(Hour, Minute);
	}
    public static void LockDayTime() {
		int w;
		Scripting.GetCurrentWeather(out w);
		LockDayTime(CurrentDayTime);
		Scripting.ForceWeatherNow(w); 
		
	}
    public static void UnlockDayTime() {
		Scripting.ReleaseTimeOfDay();
	}
    public static void LoadEnvironmentNow(GTA.Vector3 Position) {
		Scripting.RequestCollisionAtPosn(Position.X, Position.Y, Position.Z);
		Scripting.LoadAllObjectsNow();
		Scripting.LoadScene(Position.X, Position.Y, Position.Z); 
		Scripting.PopulateNow();
	}
    public static void AddExplosion(Vector3 Position) {
		AddExplosion(Position, ExplosionType.Default, 1.0f, true, false, 1.0f);
	}
    public static void AddExplosion(Vector3 Position, ExplosionType Type, float Power, bool PlaySound, bool NoVisuals, float CameraShake) {
		Scripting.AddExplosion(Position.X, Position.Y, Position.Z, (int)Type, Power, PlaySound, NoVisuals, CameraShake);
	}
    public static void AddExplosion(Vector3 Position, ExplosionType Type, float Power) {
		AddExplosion(Position, Type, Power, true, false, 1.0f);
	}
    public static Ped GetClosestPed(Vector3 Position, float Radius) {
		int ped;
		Scripting.BeginCharSearchCriteria();
		Scripting.EndCharSearchCriteria();
		
		Scripting.GetClosestChar(Position.X, Position.Y, Position.Z, Radius, true, true, out ped); 
		if (ped == 0) return null;
		return ContentCache.GetPed(ped);
	}
    public static Ped GetRandomPed(Vector3 Position, float Radius) {
		int ped;
		Scripting.BeginCharSearchCriteria();
		Scripting.EndCharSearchCriteria();
		
		Scripting.GetRandomCharInAreaOffsetNoSave(Position.X-Radius, Position.Y-Radius, Position.Z-Radius, Radius*2.0f, Radius*2.0f, Radius*2.0f, out ped);
		if (ped == 0) return null;
		return ContentCache.GetPed(ped);
	}
    public static Ped[] GetPeds(Vector3 Position, float Radius, int MaxAmount) {
		List<Ped> list = new List<Ped>();
		Ped p;
		int[] handles = GetValidPedHandles(Model.Null);

		for (int i = 0; i < handles.Length; i++) {
			p = ContentCache.GetPed(handles[i]);
			if (p.Position.DistanceTo(Position) <= Radius) {
				list.Add(p);
				if (list.Count >= MaxAmount) return list.ToArray();
			}
		}
		return list.ToArray();
	}
    public static Ped[] GetPeds(Vector3 Position, float Radius) {
		return GetPeds(Position, Radius, int.MaxValue);
	}
    public static Ped[] GetAllPeds(GTA.Model Model) {
		int[] handles = GetValidPedHandles(Model);
		Ped[] list = new Ped[handles.Length] ;
		for (int i = 0; i < handles.Length; i++) {
			list[i] = ContentCache.GetPed(handles[i]);
			
		}
		return list;
	}
    public static Ped[] GetAllPeds() {
		return GetAllPeds(Model.Null);
	}
    public static Vehicle GetClosestVehicle(Vector3 Position, float Radius, GTA.Model Model) {
		Vehicle cv = null;
		Vehicle v;	
		float cd = float.MaxValue;
		float dist;

				


		int[] handles = GetValidVehicleHandles(Model);

				

				

		for (int i = 0; i < handles.Length; i++) {
			
			v = ContentCache.GetVehicle(handles[i]);
			
			dist = v.Position.DistanceTo(Position);
			
			if ( (dist <= Radius) && (dist < cd) ) {
				cv = v;
				cd = dist;
			}
		}

				

		

		return cv;
	}
    public static Vehicle GetClosestVehicle(Vector3 Position, float Radius) {
		return GetClosestVehicle(Position, Radius, Model.Null);
	}
    public static Vehicle[] GetVehicles(Vector3 Position, float Radius, GTA.Model Model) {
		List<Vehicle> list = new List<Vehicle>();
		Vehicle v;
		int[] handles = GetValidVehicleHandles(Model);
		for (int i = 0; i < handles.Length; i++) {
			v = ContentCache.GetVehicle(handles[i]);
			if (v.Position.DistanceTo(Position) <= Radius) list.Add(v);
		}
		return list.ToArray();
	}
    public static Vehicle[] GetVehicles(Vector3 Position, float Radius) {
		return GetVehicles(Position, Radius, Model.Null);
	}
    public static Vehicle[] GetAllVehicles(GTA.Model Model) {
		int[] handles = GetValidVehicleHandles(Model);
		Vehicle[] list = new Vehicle[handles.Length] ;
		for (int i = 0; i < handles.Length; i++) {
			list[i] = ContentCache.GetVehicle(handles[i]);
		}
		return list;
	}
    public static Vehicle[] GetAllVehicles() {
		return GetAllVehicles(Model.Null);
	}
    public static GTA.Object[] GetAllObjects(GTA.Model Model) {
		int[] handles = GetValidObjectHandles(Model);
		GTA.Object[] list = new GTA.Object[handles.Length] ;
		for (int i = 0; i < handles.Length; i++) {
			list[i] = ContentCache.GetObject(handles[i]);
		}
		return list;
	}
    public static GTA.Object[] GetAllObjects() {
		return GetAllObjects(Model.Null);
	}
    public static float GetGroundZ(Vector3 Position, GroundType Type) {
		switch (Type) {
			case GroundType.Highest: {
				return GetGroundZBelow(Position.X, Position.Y, 1024.0f);
			}
			case GroundType.Lowest: {
				return GetGroundZAbove(Position.X, Position.Y, 0.0f);
			}
			case GroundType.NextBelowCurrent: {
				return GetGroundZBelow(Position.X, Position.Y, Position.Z);
			}
			case GroundType.NextAboveCurrent: {
				return GetGroundZAbove(Position.X, Position.Y, Position.Z);
			}
			
			default:
				return GetGroundZNext(Position.X, Position.Y, Position.Z); 
				
				
				
			
		}
	}
    public static float GetGroundZ(Vector3 Position) {
		return GetGroundZ(Position, GroundType.Closest);
	}
    public static Vector3 GetGroundPosition(Vector3 Position, GroundType Type) {
		float z = GetGroundZ(Position, Type);
		return new GTA.Vector3(Position.X, Position.Y, z);
	}
    public static Vector3 GetGroundPosition(Vector3 Position) {
		return GetGroundPosition(Position, GroundType.Closest);
	}
    public static Vector3 GetNextPositionOnPavement(Vector3 Position) {
		float x,y,z;
		Scripting.GetSafePositionForChar(Position.X, Position.Y, Position.Z, true, out x, out y, out z);
		return new Vector3(x,y,z);
	}
    public static Vector3 GetNextPositionOnStreet(Vector3 Position) {
		float x,y,z,h;
		int inarea, outarea;
		Vector3 p = Position;
		inarea = Scripting.GetMapAreaFromCoords(p.X,p.Y,p.Z);

		Scripting.GetNthClosestCarNodeWithHeadingOnIsland(p.X,p.Y,p.Z,1,inarea,out x,out y,out z,out h,out outarea);
		return new Vector3(x,y,z);

		
		
		
		

		
		
		
		
		
		
		
		
		
		
	}
    public static Vector3 GetPositionAround(Vector3 Position, float Distance) {
		return Position + Vector3.RandomXY() * Distance;
	}
    public static string GetStreetName(Vector3 Position) {
		int strHash0, strHash1;
		Scripting.FindStreetNameAtPosition(Position.X, Position.Y, Position.Z, out strHash0, out strHash1);
		string str1 = (new string(Scripting.GetStringFromHashKey(strHash0))).Trim();
		string str2 = (new string(Scripting.GetStringFromHashKey(strHash1))).Trim();
		if (str1.Length == 0) return str2;
		if (str2.Length == 0) return str1;
		return String.Concat( str1, ", ", str2 );
	}
    public static string GetZoneName(Vector3 Position) {
		
		return new string( Scripting.GetNameOfInfoZone(Position.X, Position.Y, Position.Z) );
	}
    public static bool isPositionBlockedByMissionEntity(Vector3 Position, float Radius) {
		float diam = Radius * 2.0f;
		return Scripting.IsPointObscuredByAMissionEntity(Position.X, Position.Y, Position.Z, diam, diam, diam);
	}
    public static void SetGroupRelationship(GTA.RelationshipGroup group, Relationship level, GTA.RelationshipGroup targetgroup) {
		Scripting.AllowGangRelationshipsToBeChangedByNextCommand(true);
		Scripting.SetRelationship((int)level,(int)group,(int)targetgroup);
	}
    public static ScriptedFire StartFire(Vector3 Position, int Unknown1, int Unknown2) {
		int fire = Scripting.StartScriptFire(Position.X, Position.Y, Position.Z, Unknown1, Unknown2);
		if (fire == 0) return null;
		return ContentCache.GetFire(fire, true);
	}
    public static ScriptedFire StartFire(Vector3 Position) {
		return StartFire(Position,1,1);
	}
    public static void ExtinguishFire(Vector3 Position, float Radius) {
		Scripting.ExtinguishFireAtPoint(Position.X, Position.Y, Position.Z, Radius);
	}
    public static void ExtinguishAllScriptFires() {
		Scripting.RemoveAllScriptFires();
	}
    public static void UnlockAllIslands() {
		Scripting.SetIntStat(363,3); 
	}
    public static void TriggerCollisionsAt(Vector3 Position) {
		Scripting.RequestCollisionAtPosn(Position.X, Position.Y, Position.Z);
	}
    public static void SetDoorState(Model model, Vector3 pos, bool locked, float angle) {
		Scripting.SetStateOfClosestDoorOfType(model.Hash, pos.X, pos.Y, pos.Z, locked, angle);
	}
    public static Ped CreatePed(Vector3 Position, GTA.Gender Gender) {
		int ped;
		if (Gender == GTA.Gender.Male) {
			Scripting.CreateRandomMaleChar(Position.X,Position.Y,Position.Z,out ped);
		} else {
			Scripting.CreateRandomFemaleChar(Position.X,Position.Y,Position.Z,out ped);
		}
		if (ped == 0) return null;
		Ped res = ContentCache.GetPed(ped);
		
		return res;
	}
    public static Ped CreatePed(Vector3 Position) {
		int ped;
		Scripting.CreateRandomChar(Position.X,Position.Y,Position.Z,out ped);
		if (ped == 0) return null;
		Ped res = ContentCache.GetPed(ped);
		
		return res;
	}
    public static Ped CreatePed(GTA.Model Model, Vector3 Position, RelationshipGroup Type) {
		if (!Model.isPed) return null;
		if (!Model.LoadToMemoryNow()) return null;
		int ped = 0;
		Scripting.CreateChar((int)Type, Model.Hash, Position.X, Position.Y, Position.Z, out ped, true);
		Model.AllowDisposeFromMemory();
		if (ped == 0) return null;
		Ped res = ContentCache.GetPed(ped);
		
		return res;
	}
    public static Ped CreatePed(GTA.Model Model, Vector3 Position) {
		Ped res = CreatePed(Model, Position, RelationshipGroup.Civillian_Male);
		if ((object)(res) == null) return null;
		if (res.Gender == Gender.Female) res.RelationshipGroup = RelationshipGroup.Civillian_Female;
		return res;
	}
    public static Vehicle CreateVehicle(Vector3 Position) {
		int car;
		int model;
		int unknown;
		Scripting.GetRandomCarModelInMemory(true,out model,out unknown);
		Scripting.CreateCar(model,Position.X,Position.Y,Position.Z,out car,true);
		if (car == 0) return null;
		return ContentCache.GetVehicle(car);
	}
    public static Vehicle CreateVehicle(GTA.Model Model, Vector3 Position) {
		if (!Model.isVehicle) return null;
		if (!Model.LoadToMemoryNow()) return null;
		int car;
		Scripting.CreateCar(Model.Handle,Position.X,Position.Y,Position.Z,out car,true);
		Model.AllowDisposeFromMemory();
		if (car == 0) return null;
		return ContentCache.GetVehicle(car);
	}
    public static Vehicle CreateMissionTrain(Vector3 Position) {
		GTA.Model Model = new GTA.Model(0x2FBC4D30);
		if (!Model.LoadToMemoryNow()) return null;
		int car;
		Scripting.CreateMissionTrain(0,Position.X,Position.Y,Position.Z,true,out car);
		Model.AllowDisposeFromMemory();
		if (car == 0) return null;
		return ContentCache.GetVehicle(car);
	}
    public static GTA.Object CreateObject(GTA.Model Model, Vector3 Position) {
		if (!Model.LoadToMemoryNow()) return null;
		
		int obj;
		Scripting.CreateObject((int)Model.Hash,Position.X,Position.Y,Position.Z,out obj,true);
		Model.AllowDisposeFromMemory();
		if (obj == 0) return null;
		return ContentCache.GetObject(obj);
	}
  }
}
namespace GTA {
  public partial class Player {
    private int pID;
    private Ped pPed;
    private Group pGroup;
    private value.PlayerSkin pSkin;
    internal int PedHandle { get {
		int c;
		Scripting.GetPlayerChar(Index,out c);
		return c;
	} }
    public Player(int ID) {
		
		this.pID=ID;
	}
    public int ID { get {
		return pID;
	} }
    public int Index { get {
		return Scripting.ConvertIntToPlayerIndex(pID);
	} }
    public Ped Character { get {
		int c = PedHandle;
		if (c == 0) return null;

		if (!Object.ReferenceEquals(pPed,null)) {
			if (c == pPed.Handle) return pPed;
			pPed.SetHandle(c);
		} else {
			pPed = ContentCache.GetPed(c);
		}
		
		return pPed;
	} }
    public GTA.Group Group { get {
		int c;
		Scripting.GetPlayerGroup(Index,out c);
		if (c == 0) return null;

		if (!Object.ReferenceEquals(pGroup,null)) {
			if (c == pGroup.Handle) return pGroup;
			pGroup.SetHandle(c, false);
		} else {
			pGroup = ContentCache.GetGroup(c, false);
		}
		return pGroup;
	} }
    public string Name { get {
		return new string( Scripting.GetPlayerName(Index) );
	} }
    public GTA.Model Model { get {
		int model;
		Scripting.GetCharModel(PedHandle, out model);
		return new GTA.Model((int)model);
	} set {
		if (!Model.isPed) return;
		if (value == Model) return;

		Room r = Character.CurrentRoom;
		float heading = Character.Heading;
		
		int health = Character.Health;
		int armor = Character.Armor;
		int wanted = WantedLevel;
		int[] ammo = Character.Weapons.GetAmmoArray();
		GTA.Weapon weap = Character.Weapons.CurrentType;

		if (!value.LoadToMemoryNow(10000)) return;
		Scripting.ChangePlayerModel(Index,(int)value.Hash);
		value.AllowDisposeFromMemory();

		Character.SetDefaultVoice();

		Character.CurrentRoom = r;
		Character.Heading = heading;
		
		Character.Health = health;
		Character.Armor = armor;
		WantedLevel = wanted;
		Character.Weapons.SetAmmoArray(ammo);
		Character.Weapons.Select(weap);
	} }
    public GTA.value.PlayerSkin Skin { get {
		if ((object)(pSkin) == null) pSkin = new value.PlayerSkin(this);
		return pSkin;
	} }
    public System.Drawing.Color Color { get {
		int R = 0; int G = 0; int B = 0;
		Scripting.GetPlayerRgbColour(Index, out R, out G, out B);
		return System.Drawing.Color.FromArgb(R,G,B);
	} }
    public GTA.Multiplayer.Team Team { get {
		int t = (int)(Scripting.GetPlayerTeam(Index));
		if (t < 0) return null;
		return new GTA.Multiplayer.Team(t);
	} set {
		if (((object)(value) == null) || (value.ID < 0) || (value.ID > 16))
			Scripting.SetPlayerTeam(Index, -1);
		else
			Scripting.SetPlayerTeam(Index, value.ID);
	} }
    public bool isActive { get {
		if (isLocalPlayer) return ((object)(Character) != null);
		return Scripting.IsNetworkPlayerActive(ID);
	} }
    public bool CanControlCharacter { get {
		return Scripting.IsPlayerControlOn(Index);
	} set {
		Scripting.SetPlayerControl(Index,value);
	} }
    public int WantedLevel { get {
		
		
		
		
		
		int wl;
		Scripting.StoreWantedLevel(Index, out wl);
		return wl;
	} set {
		if (value > 0) {
			Scripting.AlterWantedLevel(Index, value);
		} else {
			Scripting.ClearWantedLevel(Index);
		}
		Scripting.ApplyWantedLevelChangeNow(Index);
	} }
    public int Money { get {
		int s;
		Scripting.StoreScore(Index, out s);
		return s;
	} set {
		int idx = Index;
		int s;
		Scripting.StoreScore(idx, out s);
		if (value < 0) value = 0;
		Scripting.AddScore(idx,value-s);
	} }
    public int MaxHealth { set {
		Scripting.IncreasePlayerMaxHealth(Index,value+100);
	} }
    public int MaxArmor { set {
		Scripting.IncreasePlayerMaxArmour(Index,value);
	} }
    public bool isLocalPlayer { get {
		return (pID == Scripting.GetPlayerId());
	} }
    public bool isOnMission { get {
		return !Scripting.CanPlayerStartMission(Index);
	} }
    public bool isPlaying { get {
		return Scripting.IsPlayerPlaying(Index);
	} }
    public bool isPressingHorn { get {
		return Scripting.IsPlayerPressingHorn(Index);
	} }
    public bool IgnoredByEveryone { set {
		Scripting.SetEveryoneIgnorePlayer(Index, value);
	} }
    public bool CanControlRagdoll { set {
		Scripting.GivePlayerRagdollControl(Index, value);
	} }
    public bool NeverGetsTired { set {
		Scripting.SetPlayerNeverGetsTired(Index, value);
	} }
    public bool isTargetting(GTA.Object obj_) {
		return Scripting.IsPlayerTargettingObject(Index, obj_.Handle);
	}
    public bool isTargetting(Ped ped) {
		return Scripting.IsPlayerFreeAimingAtChar(Index, ped.Handle);
		
	}
    public Ped GetTargetedPed() {
		int[] list = World.GetValidPedHandles(GTA.Model.Null); 
		int idx = Index;
		for (int i = 0; i < list.Length; i++) {
			try {
				if (Scripting.IsPlayerFreeAimingAtChar(idx, list[i])) return ContentCache.GetPed(list[i]);
			} catch {}
		}
		return null;
	}
    public GTA.Vehicle LastVehicle { get {
		if (!isLocalPlayer) {
			throw new InvalidOperationException("Player.LastVehicle can only be used on the local player!");
			return null;
		}
		int car;
		Scripting.GetPlayersLastCarNoSave(out car);
		if (car == 0) return null;
		return ContentCache.GetVehicle(car);
	} }
    public void ActivateMultiplayerSkin() {
		if (!isLocalPlayer) {
			throw new InvalidOperationException("Player.ActivateMultiplayerSkin can only be used on the local player!");
			return;
		}
		Model = new GTA.Model(Scripting.GetPlayerSettingsModelChoice());
		Scripting.SetPlayerSettingsModelVariationsChoice(Index);
		Character.SetDefaultVoice();
	}
    public void TeleportTo(Vector3 Position) {
		if (!isLocalPlayer) {
			throw new InvalidOperationException("Player.TeleportTo can only be used on the local player!");
			return;
		}
		GTA.Ped p = Character;
		p.Position = Position;
		GTA.World.LoadEnvironmentNow(Position);
		if (Position.Z == 0.0f) p.Position = GTA.World.GetGroundPosition(Position, GroundType.Highest);
	}
    public void TeleportTo(float X, float Y) {
		TeleportTo(new Vector3(X,Y,0.0f));
	}
    public void SetComponentVisibility(PedComponent Component, bool Visible) {
		if (!isLocalPlayer) {
			throw new InvalidOperationException("Player.SetComponentVisibility can only be used on the local player!");
			return;
		}
		Scripting.SetDrawPlayerComponent((int)Component, Visible);
	}
    public static bool operator ==(Player left, Player right) {
		if (Object.ReferenceEquals(left,null)) return Object.ReferenceEquals(right,null);
		if (Object.ReferenceEquals(right,null)) return false;
		return (left.ID == right.ID);
	}
    public static bool operator !=(Player left, Player right) {
		return !(left == right);
	}
    public static bool operator ==(Player left, Ped right) {
		if (Object.ReferenceEquals(left,null)) return Object.ReferenceEquals(right,null);
		if (Object.ReferenceEquals(right,null)) return false;
		return (left.PedHandle == right.Handle);
	}
    public static bool operator !=(Player left, Ped right) {
		return !(left == right);
	}
    public static bool operator ==(Ped left, Player right) {
		if (Object.ReferenceEquals(left,null)) return Object.ReferenceEquals(right,null);
		if (Object.ReferenceEquals(right,null)) return false;
		return (left.Handle == right.PedHandle);
	}
    public static bool operator !=(Ped left, Player right) {
		return !(left == right);
	}
  }
}
namespace GTA {
  public partial class Ped : GTA.@base.HandleObject, GTA.@base.iComplexObject, GTA.@base.iMissionObject {
    private value.PedAnimation pAnimation;
    private value.PedSkin pSkin;
    private value.PedTasks pTasks;
    private value.WeaponCollection pWeapons;
    private value.Euphoria pEuphoria;
    internal Ped(int Handle) : base(Handle) {
		
	}
    internal void SetHandle(int Handle) {
		ContentCache.RemovePed(this);
		pHandle = Handle;
		ResetExists();
		ContentCache.AddPed(this);
	}
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		try {
			return Scripting.DoesCharExist(pHandle);
		} catch {
			return false;
		}
	}
    public virtual int MemoryAddress { get {
		return MemoryAccess.GetAddressOfPed(pHandle);
	} }
    public virtual Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetCharCoordinates(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		try{
		Scripting.SetCharCoordinates(pHandle,value.X,value.Y,value.Z);
		} catch(System.Exception ex) {
			NetHook.Log("Failed Ped mem address: " + MemoryAddress.ToString());
			throw;
		}
	} }
    public virtual float Heading { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float val;
		Scripting.GetCharHeading(pHandle,out val);
		return val;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharHeading(pHandle,value);
	} }
    public virtual Vector3 Direction { get {
		
		
		
		
		
		
		
		
		return Game.HeadingToDirection(Heading);
	} }
    public virtual Room CurrentRoom { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int ii = 0;
		int rk;
		Scripting.GetInteriorFromChar(pHandle,out ii);
		Scripting.GetKeyForCharInRoom(pHandle,out rk);
		return new Room((int)(rk),(int)(ii));
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetRoomForCharByKey( pHandle, (int)(value.RoomKey) );
	} }
    public virtual GTA.Model Model { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int model = 0;
		Scripting.GetCharModel(pHandle, out model);
		return new GTA.Model(model);
	} }
    public virtual bool Visible { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharVisible(pHandle,value);
	} }
    public virtual bool isOnFire { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharOnFire(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value) {
			int fire = Scripting.StartCharFire(pHandle);
			if (fire == 0) return;
			ContentCache.GetFire(fire, true);
		} else {
			Scripting.ExtinguishCharFire(pHandle);
		}
	} }
    public virtual bool isRequiredForMission { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsPedAMissionPed(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value)
			Scripting.SetCharAsMissionChar(pHandle);
		else
			NoLongerNeeded();
	} }
    public virtual bool FreezePosition { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.FreezeCharPosition(pHandle,value);
	} }
    public virtual Vector3 Velocity { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetCharVelocity(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharVelocity(pHandle,value.X,value.Y,value.Z);
	} }
    public virtual void ApplyForce(Vector3 Direction, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ApplyForceToPed(pHandle, 3, Direction.X, Direction.Y, Direction.Z, Rotation.X, Rotation.Y, Rotation.Z, 0 , 0, 1, 1);
	}
    public virtual void ApplyForce(Vector3 Direction) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		ApplyForce(Direction,new Vector3());
	}
    public virtual void ApplyForceRelative(Vector3 Direction, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ApplyForceToPed(pHandle, 3, Direction.X, Direction.Y, Direction.Z, Rotation.X, Rotation.Y, Rotation.Z, 0 , 1, 1, 1);
	}
    public virtual void ApplyForceRelative(Vector3 Direction) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		ApplyForceRelative(Direction,new Vector3());
	}
    public GTA.Gender Gender { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (Scripting.IsCharMale(pHandle)) return GTA.Gender.Male;
		return GTA.Gender.Female;
	} }
    public string Voice { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if ( ((object)(value) == null) || (value.Length == 0) || value.Equals("default",StringComparison.InvariantCultureIgnoreCase) ) {
			SetDefaultVoice();
			return;
		}
		string ptr = (value);
		try {
			Scripting.SetAmbientVoiceName(pHandle,ptr);
		} finally {
			
		}
	} }
    public GTA.value.PedSkin Skin { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if ((object)(pSkin) == null) pSkin = new GTA.value.PedSkin(this);
		return pSkin;
	} }
    public int Health { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int val;
		Scripting.GetCharHealth(pHandle,out val);
		return val-100;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharHealth(pHandle,value+100);
	} }
    public int MaxHealth { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharMaxHealth(pHandle,value+100);
	} }
    public int Armor { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int val;
		Scripting.GetCharArmour(pHandle,out val);
		return val;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int diff = value - Armor;
		if (diff == 0) return;
		Scripting.AddArmourToChar(pHandle,diff);
	} }
    public int Money { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetCharMoney(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharMoney(pHandle,value);
	} }
    public float HeightAboveGround { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float value = 0.0f;
		Scripting.GetCharHeightAboveGround(pHandle,out value);
		return value;
	} }
    public bool isAlive { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return !isDead;
	} }
    public bool isAliveAndWell { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return ( (Exists()) && (isAlive) && (!isInjured) ); 
	} }
    public bool isDead { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharDead(pHandle);
	} }
    public bool isGettingIntoAVehicle { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharGettingInToACar(pHandle);
	} }
    public bool isGettingUp { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharGettingUp(pHandle);
	} }
    public bool isIdle { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (Scripting.IsCharInjured(pHandle)) return false;
		if (Scripting.IsPedRagdoll(pHandle)) return false;
		if (Scripting.IsCharInAir(pHandle)) return false;
		if (Scripting.IsCharOnFire(pHandle)) return false;
		if (Scripting.IsCharDucking(pHandle)) return false;
		if (Scripting.IsCharGesturing(pHandle)) return false;
		if (Scripting.IsCharGettingInToACar(pHandle)) return false;
		if (Scripting.IsAmbientSpeechPlaying(pHandle)) return false;
		if (Scripting.IsScriptedSpeechPlaying(pHandle)) return false;
		if (Scripting.IsCharInMeleeCombat(pHandle)) return false;
		if (Scripting.IsPedInCombat(pHandle)) return false;
		if ( (Scripting.IsCharInAnyCar(pHandle)) && (!Scripting.IsCharSittingInAnyCar(pHandle)) ) return false;
		return true;
	} }
    public bool isInAir { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharInAir(pHandle);
	} }
    public bool isInCombat { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsPedInCombat(pHandle);
	} }
    public bool isInGroup { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsPedInGroup(pHandle);
	} }
    public bool isInjured { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharInjured(pHandle);
	} }
    public bool isInMeleeCombat { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharInMeleeCombat(pHandle);
	} }
    public bool isInWater { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharInWater(pHandle);
	} }
    public bool isMissionCharacter { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsPedAMissionPed(pHandle);
	} }
    public bool isOnScreen { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharOnScreen(pHandle);
	} }
    public bool isRagdoll { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsPedRagdoll(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value) {
			PreventRagdoll = false;
			Scripting.SwitchPedToRagdoll(pHandle, 10000, -1, 0, 1, 1, 0); 
		} else {
			Scripting.SwitchPedToAnimated(pHandle, false);
			
		}
	} }
    public bool isShooting { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharShooting(pHandle);
	} }
    public bool isSwimming { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharSwimming(pHandle);
	} }
    public value.PedTasks Task { get {
		
		if ((object)(pTasks) == null) pTasks = new value.PedTasks(this);
		return pTasks;
	} }
    public value.PedAnimation Animation { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if ((object)(pAnimation) == null) pAnimation = new value.PedAnimation(this);
		return pAnimation;
	} }
    public value.WeaponCollection Weapons { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if ((object)(pWeapons) == null) pWeapons = new value.WeaponCollection(this);
		return pWeapons;
	} }
    public value.Euphoria Euphoria { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if ((object)(pEuphoria) == null) pEuphoria = new value.Euphoria(this);
		return pEuphoria;
	} }
    public GTA.Vehicle CurrentVehicle { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int car;
		Scripting.GetCarCharIsUsing(pHandle, out car);
		if (car == 0) return null;
		return ContentCache.GetVehicle(car);
	} }
    public int Accuracy { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharAccuracy(pHandle,value);
	} }
    public bool AlwaysDiesOnLowHealth { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharWillMoveWhenInjured(pHandle,!value);
		Scripting.SetPedDiesWhenInjured(pHandle,value);
	} }
    public bool BlockPermanentEvents { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetBlockingOfNonTemporaryEvents(pHandle,value);
	} }
    public bool BlockWeaponSwitching { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.BlockPedWeaponSwitching(pHandle,value);
	} }
    public bool BlockGestures { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.BlockCharGestureAnims(pHandle,value);
	} }
    public bool CanBeDraggedOutOfVehicle { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharCantBeDraggedOut(pHandle,!value);
	} }
    public bool CanBeKnockedOffBike { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharCanBeKnockedOffBike(pHandle,value);
	} }
    public bool CanSwitchWeapons { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.BlockPedWeaponSwitching(pHandle,!value);
	} }
    public bool CowerInsteadOfFleeing { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharWillCowerInsteadOfFleeing(pHandle,value);
	} }
    public bool DuckWhenAimedAtByGroupMember { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetGroupCharDucksWhenAimedAt(pHandle,value);
	} }
    public bool Enemy { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharAsEnemy(pHandle,value);
	} }
    public float FireDamageMultiplier { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharFireDamageMultiplier(pHandle,value);
	} }
    public float GravityMultiplier { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharGravity(pHandle,value);
	} }
    public bool Invincible { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharInvincible(pHandle,value);
	} }
    public bool PreventRagdoll { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.UnlockRagdoll(pHandle,!value);
	} }
    public bool PriorityTargetForEnemies { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharIsTargetPriority(pHandle,value);
	} }
    public float SenseRange { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetSenseRange(pHandle,value);
	} }
    public bool WantedByPolice { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharWantedByPolice(pHandle,value);
	} }
    public bool WillDoDrivebys { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharWillDoDrivebys(pHandle,value);
	} }
    public bool WillFlyThroughWindscreen { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharWillFlyThroughWindscreen(pHandle,value);
	} }
    public bool WillUseCarsInCombat { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharWillUseCarsInCombat(pHandle,value);
	} }
    public GTA.PedType PedType { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int t;
		Scripting.GetPedType(pHandle,out t);
		return (GTA.PedType)t;
	} }
    public GTA.RelationshipGroup RelationshipGroup { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		
		return default(GTA.RelationshipGroup);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		Scripting.SetCharRelationshipGroup(pHandle,(int)value);
	} }
    public void ChangeRelationship(GTA.RelationshipGroup group, Relationship level) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		Scripting.SetCharRelationship(pHandle,(int)level,(int)group);
	}
    public void CantBeDamagedByRelationshipGroup(GTA.RelationshipGroup group, bool value) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		Scripting.SetCharNotDamagedByRelationshipGroup(pHandle,value,(int)group);
	}
    public Blip AttachBlip() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Blip.AddBlip(this);
	}
    public void AttachTo(Vehicle vehicle, GTA.Vector3 Offset) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		
		
		
		Scripting.AttachPedToCar(pHandle, vehicle.Handle, 0, Offset.X, Offset.Y, Offset.Z, 0.0f, 0.0f, 0, 0);
	}
    public void Detach() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.DetachPed(pHandle,true);
	}
    public bool isAttachedToVehicle() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsPedAttachedToAnyCar(pHandle);
	}
    public bool HasBeenDamagedBy(GTA.Weapon weapon) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.HasCharBeenDamagedByWeapon(pHandle, (int)weapon);
	}
    public bool HasBeenDamagedBy(Vehicle vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.HasCharBeenDamagedByCar(pHandle, vehicle.Handle);
	}
    public bool HasBeenDamagedBy(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.HasCharBeenDamagedByChar(pHandle, ped.Handle, false);
	}
    public bool isInVehicle(Vehicle vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharInCar(pHandle, vehicle.Handle);
	}
    public bool isInVehicle() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharInAnyCar(pHandle); 
	}
    public bool isSittingInVehicle(Vehicle vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharSittingInCar(pHandle, vehicle.Handle);
	}
    public bool isSittingInVehicle() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharSittingInAnyCar(pHandle); 
	}
    public bool isTouching(GTA.Object obj_) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!obj_.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharTouchingObject(pHandle,obj_.Handle);
	}
    public bool isTouching(Vehicle vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharTouchingVehicle(pHandle,vehicle.Handle);
	}
    public bool isTouching(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCharTouchingChar(pHandle,ped.Handle);
	}
    public bool isInArea(Vector3 Corner1, Vector3 Corner2, bool IgnoreHeight) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (IgnoreHeight)
			return Scripting.IsCharInArea2D(pHandle, Corner1.X, Corner1.Y, Corner2.X, Corner2.Y, false);
		else
			return Scripting.IsCharInArea3D(pHandle, Corner1.X, Corner1.Y, Corner1.Z, Corner2.X, Corner2.Y, Corner2.Z, false);
	}
    public GTA.Vector3 GetBonePosition(GTA.Bone Bone) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		Vector3 res = new Vector3();
		Scripting.GetPedBonePosition(pHandle,(int)Bone,0.0f,0.0f,0.0f,out res);
		return new GTA.Vector3(res.X,res.Y,res.Z);
		
		
		
		
		
		
		
		
		
	}
    public GTA.Vector3 GetOffsetPosition(GTA.Vector3 Offset) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x = 0.0f; float y = 0.0f; float z = 0.0f;
		Scripting.GetOffsetFromCharInWorldCoords(pHandle, Offset.X, Offset.Y, Offset.Z, out x, out y, out z);
		return new GTA.Vector3(x,y,z);
	}
    public void SetPathfinding(bool AllowClimbovers, bool AllowLadders, bool AllowDropFromHeight) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetPedPathMayUseClimbovers(pHandle,AllowClimbovers);
		Scripting.SetPedPathMayUseLadders(pHandle,AllowLadders);
		Scripting.SetPedPathMayDropFromHeight(pHandle,AllowDropFromHeight);
	}
    public void SetDefaultVoice() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetVoiceIdFromHeadComponent(pHandle, false, Scripting.IsCharMale(pHandle));
	}
    public void GiveFakeNetworkName(string Name, System.Drawing.Color Color) { throw new System.NotImplementedException(); }
    public void RemoveFakeNetworkName() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.RemoveFakeNetworkNameFromPed(pHandle);
	}
    public void FleeByVehicle(GTA.Vehicle Vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!Vehicle.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ForcePedToFleeWhilstDrivingVehicle(pHandle,Vehicle.Handle);
	}
    public void ForceHelmet(bool enable) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (enable) {
			Scripting.GivePedHelmet(pHandle);
		} else {
			Scripting.RemovePedHelmet(pHandle,true);
		}
	}
    public void ForceRagdoll(int duration, bool TryToStayUpright) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		PreventRagdoll = false;
		Scripting.SwitchPedToRagdoll(pHandle, 10000, duration, (TryToStayUpright ? 2 : 0), 1, 1, 0); 
		
		
		
		
	}
    public void SetDefensiveArea(Vector3 Position, float Radius) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharSphereDefensiveArea(pHandle, Position.X, Position.Y, Position.Z, Radius);
	}
    public void MakeProofTo(bool Bullets, bool Fire, bool Explosions, bool FallingDamage, bool MeleeAttacks) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharProofs(pHandle, Bullets, Fire, Explosions, FallingDamage, MeleeAttacks);
	}
    public void ShootAt(Vector3 Position) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.FirePedWeapon(pHandle, Position.X, Position.Y, Position.Z);
	}
    public void WarpIntoVehicle(GTA.Vehicle Vehicle, VehicleSeat Seat) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!Vehicle.Exists()) { throw new NonExistingObjectException(); };
		if (Seat <= VehicleSeat.None) return;
		if (Seat == VehicleSeat.Driver) {
			Scripting.WarpCharIntoCar(pHandle,Vehicle.Handle);
		} else {
			if (isInVehicle(Vehicle))
				Scripting.WarpCharFromCarToCar(pHandle,Vehicle.Handle,(int)Seat); 
			else
				Scripting.WarpCharIntoCarAsPassenger(pHandle,Vehicle.Handle,(int)Seat);
		}
	}
    public void DropCurrentWeapon() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ForceCharToDropWeapon(pHandle);
	}
    public void LeaveGroup() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.RemoveCharFromGroup(pHandle);
	}
    public void LeaveVehicle() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskLeaveAnyCar(pHandle);
	}
    public void RandomizeOutfit() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharRandomComponentVariation(pHandle);
	}
    public void BecomeMissionCharacter() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharAsMissionChar(pHandle);
	}
    public void CancelAmbientSpeech() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.CancelCurrentlyPlayingAmbientSpeech(pHandle);
	}
    public void SayAmbientSpeech(string PhraseID) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		CancelAmbientSpeech();
		string ptr = (PhraseID);
		Scripting.SayAmbientSpeech(pHandle,ptr,1,1,0);
		
	}
    public void StartKillingSpree(bool alsoAttackPlayer) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		

		int i = 1;
		if (alsoAttackPlayer) i = 0;
		for (; i <= 22; i++) {
			
			ChangeRelationship((GTA.RelationshipGroup)i, GTA.Relationship.Hate);
		}
		
		AlwaysDiesOnLowHealth = true;
		
		
		if (isInVehicle()) {
		   WillUseCarsInCombat = true;
         WillDoDrivebys = true;
		}

		

		
		
		
  

		Task.ClearAll();
      Task.AlwaysKeepTask = true;
		
		
		
		Task.FightAgainstHatedTargets(20.0F);
		
	}
    public virtual void NoLongerNeeded() {
		if (!this.Exists()) return ;
		int p = pHandle;
		Scripting.MarkCharAsNoLongerNeeded(out p);
	}
    public void Die() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		Health = -100;
	}
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		int ped = pHandle;
		Scripting.DeleteChar(out ped);
		
	}
    public Player GetControllingPlayer() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Player[] pl = Game.PlayerList;
		for (int i = 0; i < pl.Length; i++) {
			if (this == pl[i].Character) return pl[i];
		}
		return null;
	}
    public static implicit operator Ped(Player source) {
		return source.Character;
	}
  }
}
namespace GTA {
  public partial class PedCollection : List<Ped> {
    public PedCollection() {}
    public void OrderByDistanceTo(Vector3 Position) {
		PedDistanceComparer compare = new PedDistanceComparer(Position);
		Sort(compare);
	}
    public void RemoveDead() {
		for (int i = Count-1; i>=0; i--) {
			if (!this[i].isAliveAndWell) {
				RemoveAt(i);
			}
		}
	}
  }
  internal partial class PedDistanceComparer : IComparer<Ped> {
    private Vector3 pos;
    public PedDistanceComparer(Vector3 Position) {
			this.pos = Position;
		}
    public virtual int Compare(Ped x, Ped y) {
		float dx = (pos - x.Position).Length();
		float dy = (pos - y.Position).Length();
		if (dx>dy) return 1;
		if (dx<dy) return -1;
		return 0;
	}
  }
}
namespace GTA {
  public partial class Group : GTA.@base.HandleObject, GTA.@base.iGroup, GTA.@base.iDeletable, System.Collections.Generic.IEnumerable<Ped> {
    protected static int MAX_GROUP_SIZE = 7;
    internal Group(int Handle) : base(Handle) {
		
	}
    internal void SetHandle(int Handle, bool CreatedByMe) {
		ContentCache.RemoveGroup(this);
		pHandle = Handle;
		ResetExists();
		ContentCache.AddGroup(this, CreatedByMe);
	}
    internal override bool InternalCheckExists() {
		return Scripting.DoesGroupExist(pHandle);
	}
    public Group(Ped Leader) : base(0) {
		int g;
		Scripting.CreateGroup(false,out g,true);
		pHandle = g;
		this.Leader = Leader;
		ContentCache.AddGroup(this, true);
	}
    public virtual Ped Leader { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int p;
		Scripting.GetGroupLeader(pHandle,out p);
		if (p == 0) return null;
		return ContentCache.GetPed(p);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!value.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetGroupLeader(pHandle,value.Handle);
	} }
    public virtual int MemberCount { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int s,c; 
		Scripting.GetGroupSize(pHandle,out s,out c);
		return c;
	} }
    public int MaxMemberCount { get {
		return MAX_GROUP_SIZE;
	} }
    public int FollowStatus { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetGroupFollowStatus(pHandle,value);
	} }
    public int Formation { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetGroupFormation(pHandle,value);
	} }
    public float FormationSpacing { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetGroupFormationSpacing(pHandle,value);
	} }
    public float SeparationRange { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetGroupSeparationRange(pHandle,value);
	} }
    public bool isLeader(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsGroupLeader(ped.Handle,pHandle);
	}
    public bool isMember(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsGroupMember(ped.Handle,pHandle);
	}
    public bool AddMember(Ped ped, bool NeverLeave) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		if (MemberCount >= MaxMemberCount) return false;
		Scripting.SetGroupMember(pHandle,ped.Handle);
		if (NeverLeave) Scripting.SetCharNeverLeavesGroup(ped.Handle,true);
		return true;
	}
    public virtual bool AddMember(Ped ped) {
		return AddMember(ped,false);
	}
    public Ped GetMember(int Index) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		int p;
		Scripting.GetGroupMember(pHandle,Index,out p);
		if (p == 0) return null;
		return ContentCache.GetPed(p);
	}
    public void RemoveMember(Ped ped) {
		if (!isMember(ped)) return;
		ped.LeaveGroup();
		ForceNextExistsCheck();
	}
    public void RemoveMember(int Index) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int p;
		Scripting.GetGroupMember(pHandle,Index,out p);
		if (p != 0) Scripting.RemoveCharFromGroup(p);
		ForceNextExistsCheck();
	}
    public void RemoveAllMembers() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		for (int i = MemberCount-1; i >= 0; i--) {
			RemoveMember(i);
		}
		ForceNextExistsCheck();
	}
    public Ped[] ToArray(bool IncludingLeader) {
		return ToList(IncludingLeader).ToArray();
	}
    public PedCollection ToList(bool IncludingLeader) {
		Ped p;
		PedCollection list = new PedCollection();
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (IncludingLeader) {
			p = Leader;
			if (!Object.ReferenceEquals(p,null)) list.Add(p);
		}
		for (int i = 0; i<MemberCount; i++) {
			p = GetMember(i);
			if (!Object.ReferenceEquals(p,null)) list.Add(p);
		}
		return list;
	}
    public void EnterVehicle(Vehicle vehicle, bool WithLeader, bool KeepCurrentDriver) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		PedCollection m = ToList(false);
		m.OrderByDistanceTo(vehicle.Position);
		if (WithLeader) {
			Ped l = Leader;
			if (!Object.ReferenceEquals(l,null)) m.Insert(0,l);
		}
		if (m.Count == 0) return;
		if ((KeepCurrentDriver) && (vehicle.isSeatFree(VehicleSeat.Driver))) KeepCurrentDriver = false;

		int mid = 0;
		if (!KeepCurrentDriver) {
			m[mid].Task.EnterVehicle(vehicle, VehicleSeat.Driver);
			mid++;
		}
		int seats = vehicle.PassengerSeats;
		for (int seat = 0; seat < seats; seat++) {
			if (mid >= m.Count) return;
			m[mid].Task.EnterVehicle(vehicle, (VehicleSeat)seat);
			mid++;
		}

		
		
		

		
		
		
		
		
		
		
		
		
		
		
	}
    public virtual void Delete() {
		
		 if (!ExistsForced()) return;
		SetExistsFalse();
		if (pHandle == 0) return;
		try {
			Scripting.RemoveGroup(pHandle);
		} catch { }
	}
    public static bool operator ==(Group left, Group right) {
		return (left.Handle == right.Handle);
	}
    public static bool operator !=(Group left, Group right) {
		return !(left == right);
	}
    
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() {
        System.Collections.Generic.List<Ped> l = new System.Collections.Generic.List<Ped>(); for (int i = MemberCount; i >= 0; i--) { Ped p = GetMember(i); if ((object)p != null) l.Add(p); } return l.GetEnumerator();
    }
    public virtual System.Collections.Generic.IEnumerator<Ped> GetEnumerator() {
        System.Collections.Generic.List<Ped> l = new System.Collections.Generic.List<Ped>(); for (int i = MemberCount; i >= 0; i--) { Ped p = GetMember(i); if ((object)p != null) l.Add(p); } return l.GetEnumerator();
    }
  }
}
namespace GTA {
  public partial class Vehicle : GTA.@base.HandleObject, GTA.@base.iComplexObject, GTA.@base.iMissionObject {
    private Dictionary<GTA.VehicleDoor,GTA.value.VehicleDoor> pDoorCache;
    private Dictionary<int,GTA.value.VehicleExtra> pExtraCache;
    private static Vehicle pAnyVehicle = new Vehicle(0);
    internal Vehicle(int Handle) : base(Handle) {
		
	}
    internal static Vehicle AnyVehicle { get { return pAnyVehicle; } }
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		
		
		try {
			if (Position == GTA.Vector3.Zero) return false;
			return Scripting.DoesVehicleExist(pHandle);
		} catch {
			return false;
		}
	}
    public virtual int MemoryAddress { get {
		return MemoryAccess.GetAddressOfVehicle(pHandle);
	} }
    public virtual Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		
		return MemoryAccess.GetPositionOfVehicle(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarCoordinates(pHandle,value.X,value.Y,value.Z);
	} }
    public virtual float Heading { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float val;
		Scripting.GetCarHeading(pHandle,out val);
		return val;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarHeading(pHandle,value);
	} }
    public virtual Vector3 Direction { get {
		return Game.HeadingToDirection(Heading);
	} }
    public Vector3 Rotation { get {
		return RotationQuaternion.ToRotation();
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		RotationQuaternion = Quaternion.FromRotation(value);
	} }
    public Quaternion RotationQuaternion { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z,w;
		Scripting.GetVehicleQuaternion(pHandle,out x,out y,out z,out w);
		return new Quaternion(x,y,z,w);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetVehicleQuaternion(pHandle,value.X,value.Y,value.Z,value.W);
	} }
    public virtual Room CurrentRoom { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int ii = 0;
		int rk = 0;
		Scripting.GetInteriorFromCar(pHandle,out ii);
		Scripting.GetKeyForCarInRoom(pHandle,out rk);
		return new Room((int)(rk),(int)(ii));
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetRoomForCarByKey( pHandle, (int)(value.InteriorID) );
	} }
    public float CurrentRPM { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return MemoryAccess.GetVehicleRPM(pHandle);
	} }
    public virtual GTA.Model Model { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int model = 0;
		Scripting.GetCarModel(pHandle, out model);
		return new GTA.Model(model);
	} }
    public virtual bool Visible { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarVisible(pHandle,value);
	} }
    public virtual bool isOnFire { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarOnFire(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value) {
			int fire = Scripting.StartCarFire(pHandle);
			if (fire == 0) return;
			ContentCache.GetFire(fire, true);
		} else {
			Scripting.ExtinguishCarFire(pHandle);
		}
	} }
    public virtual bool isRequiredForMission { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarAMissionCar(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value)
			Scripting.SetCarAsMissionCar(pHandle);
		else
			NoLongerNeeded();
	} }
    public virtual bool FreezePosition { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.FreezeCarPosition(pHandle,value);
	} }
    public virtual Vector3 Velocity { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		
		return Direction * Speed;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		ApplyForce(value-Velocity);
	} }
    public virtual void ApplyForce(Vector3 Direction, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ApplyForceToCar(pHandle, 3, Direction.X, Direction.Y, Direction.Z, Rotation.X, Rotation.Y, Rotation.Z, 0 , 0, 1, 1);
	}
    public virtual void ApplyForce(Vector3 Direction) {
		ApplyForce(Direction,new Vector3());
	}
    public virtual void ApplyForceRelative(Vector3 Direction, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ApplyForceToCar(pHandle, 3, Direction.X, Direction.Y, Direction.Z, Rotation.X, Rotation.Y, Rotation.Z, 0 , 1, 1, 1);
	}
    public virtual void ApplyForceRelative(Vector3 Direction) {
		ApplyForceRelative(Direction,new Vector3());
	}
    public bool AllowSirenWithoutDriver { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetSirenWithNoDriver(pHandle, value);
	} }
    public bool CanBeDamaged { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarCanBeDamaged(pHandle,value);
	} }
    public bool CanBeVisiblyDamaged { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarCanBeVisiblyDamaged(pHandle,value);
	} }
    public bool CanTiresBurst { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCanBurstCarTyres(pHandle,value);
	} }
    public float Dirtyness { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float res;
		Scripting.GetVehicleDirtLevel(pHandle,out res);
		return res;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetVehicleDirtLevel(pHandle,value);
	} }
    public GTA.DoorLock DoorLock { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int stat;
		Scripting.GetCarDoorLockStatus(pHandle,out stat);
		return (GTA.DoorLock)stat;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.LockCarDoors(pHandle, (int)value);
	} }
    public float EngineHealth { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetEngineHealth(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetEngineHealth(pHandle,value);
		if (value <= 0.0F) Scripting.SetCarEngineOn(pHandle, false, true);
	} }
    public bool EngineRunning { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return (CurrentRPM > 0.0f);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value)
			Scripting.SetCarEngineOn(pHandle,true,false); 
		else
			Scripting.SetCarEngineOn(pHandle,false,false);
	} }
    public bool HazardLightsOn { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetVehHazardLights(pHandle,value);
	} }
    public bool InteriorLightOn { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetVehInteriorlight(pHandle,value);
	} }
    public int Health { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int val;
		Scripting.GetCarHealth(pHandle,out val);
		return val;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarHealth(pHandle,value);
	} }
    public bool isDriveable { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsVehDriveable(pHandle);
	} }
    public bool isOnAllWheels { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsVehicleOnAllWheels(pHandle);
	} }
    public bool isOnScreen { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarOnScreen(pHandle);
	} }
    public bool isAlive { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return !Scripting.IsCarDead(pHandle);
	} }
    public bool isUpright { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarUpright(pHandle);
	} }
    public bool isUpsideDown { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarUpsidedown(pHandle);
	} }
    public string Name { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int model;
		Scripting.GetCarModel(pHandle, out model);
		return new string(Scripting.GetDisplayNameFromVehicleModel((int)model));
	} }
    public bool LightsOn { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return false;
	} }
    public bool NeedsToBeHotwired { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetNeedsToBeHotwired(pHandle,value);
	} }
    public int PassengerSeats { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int val;
		Scripting.GetMaximumNumberOfPassengers(pHandle,out val);
		return val;
	} }
    public float PetrolTankHealth { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetPetrolTankHealth(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetPetrolTankHealth(pHandle,value);
	} }
    public bool PreviouslyOwnedByPlayer { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetHasBeenOwnedByPlayer(pHandle,value);
	} }
    public bool SirenActive { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarSirenOn(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SwitchCarSiren(pHandle, value);
	} }
    public float Speed { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float s;
		Scripting.GetCarSpeed(pHandle,out s);
		return s;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (Model.isTrain) {
			Scripting.SetTrainSpeed(pHandle,value);
			Scripting.SetTrainCruiseSpeed(pHandle,value);
		} else {
			Scripting.SetCarForwardSpeed(pHandle,value);
		}
	} }
    public GTA.ColorIndex Color { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetCarColours(pHandle,out c1,out c2);
		return new GTA.ColorIndex((int)c1);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetCarColours(pHandle,out c1,out c2);
		c1 = (int)value.Index;
		Scripting.ChangeCarColour(pHandle,c1,c2);
	} }
    public GTA.ColorIndex SpecularColor { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetExtraCarColours(pHandle,out c1,out c2);
		return new GTA.ColorIndex((int)c1);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetExtraCarColours(pHandle,out c1,out c2);
		c1 = (int)value.Index;
		Scripting.SetExtraCarColours(pHandle,c1,c2);
	} }
    public GTA.ColorIndex FeatureColor1 { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetCarColours(pHandle,out c1,out c2);
		return new GTA.ColorIndex((int)c2);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetCarColours(pHandle,out c1,out c2);
		c2 = (int)value.Index;
		Scripting.ChangeCarColour(pHandle,c1,c2);
	} }
    public GTA.ColorIndex FeatureColor2 { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetExtraCarColours(pHandle,out c1,out c2);
		return new GTA.ColorIndex((int)c2);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c1,c2;
		Scripting.GetExtraCarColours(pHandle,out c1,out c2);
		c2 = (int)value.Index;
		Scripting.SetExtraCarColours(pHandle,c1,c2);
	} }
    public Blip AttachBlip() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Blip.AddBlip(this);
	}
    public value.VehicleDoor Door(GTA.VehicleDoor index) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		GTA.value.VehicleDoor res;
		if ((object)(pDoorCache) == null) {
			pDoorCache = new Dictionary<GTA.VehicleDoor,GTA.value.VehicleDoor>();
		} else {
			if (pDoorCache.TryGetValue(index, out res)) return res;
		}
		res = new GTA.value.VehicleDoor(this, index);
		pDoorCache.Add(index, res);
		return res;
	}
    public value.VehicleExtra Extras(int index) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		GTA.value.VehicleExtra res;
		if ((object)(pExtraCache) == null) {
			pExtraCache = new Dictionary<int,GTA.value.VehicleExtra>();
		} else {
			if (pExtraCache.TryGetValue(index, out res)) return res;
		}
		res = new GTA.value.VehicleExtra(this, index);
		pExtraCache.Add(index, res);
		return res;
	}
    public GTA.Ped CreatePedOnSeat(VehicleSeat Seat) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		if (Seat <= VehicleSeat.None) return null;
		if (!isSeatFree(Seat)) return null;
		int ped;
		if (Seat == VehicleSeat.Driver)
			Scripting.CreateRandomCharAsDriver(pHandle,out ped);
		else
			Scripting.CreateRandomCharAsPassenger(pHandle,(int)Seat,out ped);
		if (ped == 0) return null;
		return ContentCache.GetPed(ped);
	}
    public GTA.Ped CreatePedOnSeat(VehicleSeat Seat, GTA.Model model, RelationshipGroup Type) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		if (Seat <= VehicleSeat.None) return null;
		if (!isSeatFree(Seat)) return null;
		model.LoadToMemoryNow();
		int ped;
		if (Seat == VehicleSeat.Driver)
			Scripting.CreateCharInsideCar(pHandle,(int)Type,(int)model.Hash,out ped);
		else
			Scripting.CreateCharAsPassenger(pHandle,(int)Type,(int)model.Hash,(int)Seat,out ped);
		model.AllowDisposeFromMemory();
		if (ped == 0) return null;
		return ContentCache.GetPed(ped);
	}
    public GTA.Ped CreatePedOnSeat(VehicleSeat Seat, GTA.Model model) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		GTA.Ped res = CreatePedOnSeat(Seat,model,RelationshipGroup.Civillian_Male);
		if ((object)(res) == null) return null;
		if (res.Gender == Gender.Female) res.RelationshipGroup = RelationshipGroup.Civillian_Female;
		return res;
	}
    public GTA.Ped GetPedOnSeat(VehicleSeat Seat) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int ped;
		if (Seat <= VehicleSeat.None) return null;
		if (Seat == VehicleSeat.Driver)
			Scripting.GetDriverOfCar(pHandle,out ped);
		else if (Scripting.IsCarPassengerSeatFree(pHandle,(int)Seat))
			return null;
		else
			Scripting.GetCharInCarPassengerSeat(pHandle,(int)Seat,out ped);
		if (ped == 0) return null;
		return ContentCache.GetPed(ped);
	}
    public bool isSeatFree(VehicleSeat Seat) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (Seat <= VehicleSeat.None) return false;
		if (Seat == VehicleSeat.AnyPassengerSeat) {
			for (int i = 0; i < PassengerSeats; i++) {
				if (isSeatFree((VehicleSeat)i)) return true;
			}
			return false;
		} else if (Seat == VehicleSeat.Driver) {
			int ped;
			Scripting.GetDriverOfCar(pHandle,out ped);
			return (ped == 0);
		} else {
			return Scripting.IsCarPassengerSeatFree(pHandle,(int)Seat);
		}
	}
    public bool isTouching(Vehicle vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarTouchingCar(pHandle, vehicle.Handle);
	}
    public VehicleSeat GetFreeSeat() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (isSeatFree(VehicleSeat.Driver)) return VehicleSeat.Driver;
		return GetFreePassengerSeat();
	}
    public VehicleSeat GetFreePassengerSeat() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int count = PassengerSeats;
		for (int i = 0; i<count; i++) {
			if (isSeatFree((VehicleSeat)i)) return (VehicleSeat)i;
		}
		return VehicleSeat.None;
	}
    public GTA.Vector3 GetOffsetPosition(GTA.Vector3 Offset) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x = 0.0f; float y = 0.0f; float z = 0.0f;
		Scripting.GetOffsetFromCarInWorldCoords(pHandle, Offset.X, Offset.Y, Offset.Z, out x, out y, out z);
		return new GTA.Vector3(x,y,z);
	}
    public GTA.Vector3 GetOffset(GTA.Vector3 Position) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x = 0.0f; float y = 0.0f; float z = 0.0f;
		Scripting.GetOffsetFromCarGivenWorldCoords(pHandle, Position.X, Position.Y, Position.Z, out x, out y, out z);
		return new GTA.Vector3(x,y,z);
	}
    public bool IsTireBurst(GTA.VehicleWheel wheel) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarTyreBurst(pHandle, (int)wheel);
	}
    public void BurstTire(GTA.VehicleWheel wheel) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.BurstCarTyre(pHandle, (int)wheel);
	}
    public void FixTire(GTA.VehicleWheel wheel) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		int offset = 0;
		switch (wheel)
		{
		case GTA.VehicleWheel.FrontLeft:
			offset = 0x1680;
			break;
		case GTA.VehicleWheel.FrontRight:
			offset = 0x1960;
			break;
		case GTA.VehicleWheel.CenterLeft:
			offset = 0x1C40;
			break;
		case GTA.VehicleWheel.CenterRight:
			offset = 0x1DB0;
			break;
		case GTA.VehicleWheel.RearLeft:
			offset = 0x17F0;
			break;
		case GTA.VehicleWheel.RearRight:
			offset = 0x1AD0;
			break;
		}
		if (offset == 0) return;
		;
		Scripting.FixCarTyre(pHandle, (int)wheel);
	}
    public void CloseAllDoors() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.CloseAllCarDoors(pHandle);
	}
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		int car = pHandle;
		Scripting.DeleteCar(out car);
	}
    public void EveryoneLeaveVehicle() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskEveryoneLeaveCar(pHandle);
	}
    public void PassengersLeaveVehicle(bool Immediately) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Ped p;
		int seats = PassengerSeats;
		for (int seat = 0; seat < seats; seat++) {
			p = GetPedOnSeat((VehicleSeat)seat);
			if ((object)(p) != null) { 
				if (Immediately)
					p.Task.LeaveVehicleImmediately(this);
				else
					p.Task.LeaveVehicle(this,true);
			}
		}
	}
    public void PassengersLeaveVehicle() {
		PassengersLeaveVehicle(false);
	}
    public void Explode() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ExplodeCar(pHandle, true, false);
	}
    public virtual void NoLongerNeeded() {
		if (!this.Exists()) return ;
		int h = pHandle;
		Scripting.MarkCarAsNoLongerNeeded(out h);
	}
    public void PlaceOnGroundProperly() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarOnGroundProperly(pHandle);
	}
    public void PlaceOnNextStreetProperly() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float tX, tY, tZ, tH;
		Vector3 p = Position;
		for (int i = 1; i<40; i++) {
			Scripting.GetNthClosestCarNodeWithHeading(p.X,p.Y,p.Z,i,out tX,out tY,out tZ,out tH);
			if (!Scripting.IsPointObscuredByAMissionEntity(tX,tY,tZ,5.0f,5.0f,5.0f)) {
				Heading = tH;
				Position = new Vector3(tX,tY,tZ);
				PlaceOnGroundProperly();
				return;
			}
		}
	}
    public void Repair() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.FixCar(pHandle);
	}
    public void MakeProofTo(bool Bullets, bool Fire, bool Explosions, bool Collisions, bool MeleeAttacks) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCarProofs(pHandle, Bullets, Fire, Explosions, Collisions, MeleeAttacks);
	}
    public void SoundHorn(int duration) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SoundCarHorn(pHandle,duration);
	}
    public void Wash() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Dirtyness = 0.0f;
		Scripting.WashVehicleTextures(pHandle,255);
	}
  }
}
namespace GTA {
  public partial class Object : GTA.@base.HandleObject, GTA.@base.iComplexObject {
    internal Object(int Handle) : base(Handle) {
	}
    internal bool RecordCollisions { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectRecordsCollisions(pHandle,value);
	} }
    internal bool Dynamic { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectDynamic(pHandle,value);
	} }
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		try {
			return Scripting.DoesObjectExist(pHandle);
		} catch {
			return false;
		}
	}
    public virtual int MemoryAddress { get {
		return MemoryAccess.GetAddressOfObject(pHandle);
	} }
    public virtual Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetObjectCoordinates(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectCoordinates(pHandle,value.X,value.Y,value.Z);
	} }
    public virtual Vector3 Rotation { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		
		
		return RotationQuaternion.ToRotation();
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectRotation(pHandle,value.X,value.Y,value.Z);
	} }
    public Quaternion RotationQuaternion { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z,w;
		Scripting.GetObjectQuaternion(pHandle,out x,out y,out z,out w);
		return new Quaternion(x,y,z,w);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectQuaternion(pHandle,value.X,value.Y,value.Z,value.W);
	} }
    public virtual float Heading { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float val;
		Scripting.GetObjectHeading(pHandle,out val);
		return val;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectHeading(pHandle,value);
	} }
    public virtual Vector3 Direction { get {
		return Game.HeadingToDirection(Heading);
	} }
    public virtual Room CurrentRoom { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		int rk;
		
		Scripting.GetRoomKeyFromObject(pHandle,out rk);
		return new Room((int)(rk),(int)(0));
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.AddObjectToInteriorRoomByKey(pHandle,(int)(value.RoomKey));
	} }
    public virtual GTA.Model Model { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int model;
		Scripting.GetObjectModel(pHandle, out model);
		return new GTA.Model((int)model);
	} }
    public virtual bool Visible { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectVisible(pHandle,value);
	} }
    public virtual bool isOnFire { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsObjectOnFire(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value) {
			int fire = Scripting.StartObjectFire(pHandle);
			if (fire == 0) return;
			ContentCache.GetFire(fire, true);
		} else {
			Scripting.ExtinguishObjectFire(pHandle);
		}
	} }
    public virtual bool FreezePosition { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.FreezeObjectPosition(pHandle,value);
	} }
    public virtual Vector3 Velocity { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetObjectVelocity(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		ApplyForce(value-Velocity);
	} }
    public virtual void ApplyForce(Vector3 Direction, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ApplyForceToObject(pHandle, 3, Direction.X, Direction.Y, Direction.Z, Rotation.X, Rotation.Y, Rotation.Z, 0 , 0, 1, 1);
	}
    public virtual void ApplyForce(Vector3 Direction) {
		ApplyForce(Direction,new Vector3());
	}
    public virtual void ApplyForceRelative(Vector3 Direction, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ApplyForceToObject(pHandle, 3, Direction.X, Direction.Y, Direction.Z, Rotation.X, Rotation.Y, Rotation.Z, 0 , 1, 1, 1);
	}
    public virtual void ApplyForceRelative(Vector3 Direction) {
		ApplyForceRelative(Direction,new Vector3());
	}
    public bool isAttachedSomewhere { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsObjectAttached(pHandle);
	} }
    public bool Collision { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetObjectCollision(pHandle,value);
	} }
    public GTA.Vector3 GetOffsetPosition(GTA.Vector3 Offset) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x = 0.0f; float y = 0.0f; float z = 0.0f;
		Scripting.GetOffsetFromObjectInWorldCoords(pHandle, Offset.X, Offset.Y, Offset.Z, out x, out y, out z);
		return new GTA.Vector3(x,y,z);
	}
    public Blip AttachBlip() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Blip.AddBlip(this);
	}
    public void AttachToPed(Ped ped, Bone bone, Vector3 PositionOffset, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		CurrentRoom = ped.CurrentRoom;
		if (isAttachedSomewhere) Detach();
		Scripting.AttachObjectToPed(pHandle, ped.Handle, (int)bone, PositionOffset.X, PositionOffset.Y, PositionOffset.Z, Rotation.X, Rotation.Y, Rotation.Z, 0);
	}
    public void AttachToVehicle(Vehicle vehicle, Vector3 PositionOffset, Vector3 Rotation) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		
		if (isAttachedSomewhere) Detach();
		Scripting.AttachObjectToCar(pHandle, vehicle.Handle, 0, PositionOffset.X, PositionOffset.Y, PositionOffset.Z, Rotation.X, Rotation.Y, Rotation.Z);
	}
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		int obj = pHandle;
		Scripting.DeleteObject(out obj);
		
	}
    public void Detach() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.DetachObject(pHandle,true);
	}
    public virtual void NoLongerNeeded() {
		if (!this.Exists()) return ;
		int h = pHandle;
		Scripting.MarkObjectAsNoLongerNeeded(out h);
	}
  }
}
namespace GTA {
  public partial class Blip : GTA.@base.HandleObject, GTA.@base.iPositioned, GTA.@base.iDeletable, GTA.@base.iAddressableObject {
    internal Blip(int Handle) : base(Handle) {
		
	}
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		try {
			return Scripting.DoesBlipExist(pHandle);
		} catch {
			return false;
		}
	}
    public virtual int MemoryAddress { get {
		return MemoryAccess.GetAddressOfBlip(pHandle);
	} }
    public virtual GTA.Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int id;
		float x, y, z;

		
		
		
		
		
		


		switch (Type) {
			case BlipType.Vehicle:
				id = Scripting.GetBlipInfoIdCarIndex(pHandle);
				if (!Scripting.DoesVehicleExist(id)) return new Vector3();
				Scripting.GetCarCoordinates(id,out x,out y,out z);
				return new GTA.Vector3(x,y,z);

			case BlipType.Ped:
				id = Scripting.GetBlipInfoIdPedIndex(pHandle);
				if (!Scripting.DoesCharExist(id)) return new Vector3();
				Scripting.GetCharCoordinates(id,out x,out y,out z);
				return new GTA.Vector3(x,y,z);

			case BlipType.Object:
				id = Scripting.GetBlipInfoIdObjectIndex(pHandle);
				if (!Scripting.DoesObjectExist(id)) return new Vector3();
				Scripting.GetObjectCoordinates(id,out x,out y,out z);
				return new GTA.Vector3(x,y,z);

			case BlipType.Coordinate:
			case BlipType.Contact: 
				if (!Scripting.DoesBlipExist(pHandle)) return new Vector3();

				return MemoryAccess.GetPositionOfBlip(pHandle);

				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				
				

			case BlipType.Pickup:
				id = Scripting.GetBlipInfoIdPickupIndex(pHandle);
				if (!Scripting.DoesPickupExist(id)) return new Vector3();
				Scripting.GetPickupCoordinates(id,out x,out y,out z);
				return new GTA.Vector3(x,y,z);
		}
		return new GTA.Vector3();
	} set {
		throw new Exception("Blip position can't be set");
	} }
    public BlipColor Color { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int c;
		Scripting.GetBlipColour(pHandle,out c);
		return (BlipColor)c;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipColour(pHandle,(int)value);
	} }
    public BlipDisplay Display { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return (BlipDisplay)Scripting.GetBlipInfoIdDisplay2(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipDisplay(pHandle,(int)value);
	} }
    public int Priority { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipPriority(pHandle,(int)value);
	} }
    public bool Friendly { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetBlipAsFriendly(pHandle,value);
	} }
    public float Scale { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipScale(pHandle,value);
	} }
    public float Transparency { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipAlpha(pHandle,value);
	} }
    public BlipIcon Icon { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return (BlipIcon)Scripting.GetBlipSprite(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipSprite(pHandle,(int)value);
	} }
    public bool ShowOnlyWhenNear { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsBlipShortRange(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetBlipAsShortRange(pHandle,value);
	} }
    public string Name { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return new string(Scripting.GetBlipName(pHandle));
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipNameFromAscii(pHandle,value);
	} }
    public bool RouteActive { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetRoute(pHandle,value);
	} }
    public BlipType Type { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return (BlipType)Scripting.GetBlipInfoIdType(pHandle);
	} }
    public @base.Object GetAttachedItem() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int id;
		switch (Type) {
			case BlipType.Vehicle:
				id = Scripting.GetBlipInfoIdCarIndex(pHandle);
				if (!Scripting.DoesVehicleExist(id)) return null;
				return ContentCache.GetVehicle(id);

			case BlipType.Ped:
				id = Scripting.GetBlipInfoIdPedIndex(pHandle);
				if (!Scripting.DoesCharExist(id)) return null;
				return ContentCache.GetPed(id);

			case BlipType.Object:
				id = Scripting.GetBlipInfoIdObjectIndex(pHandle);
				if (!Scripting.DoesObjectExist(id)) return null;
				return ContentCache.GetObject(id);

			case BlipType.Pickup:
				id = Scripting.GetBlipInfoIdPickupIndex(pHandle);
				if (!Scripting.DoesPickupExist(id)) return null;
				return ContentCache.GetPickup(id);
		}
		return null;
	}
    public void SetColorRGB(System.Drawing.Color color) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ChangeBlipColour(pHandle,(int)color.ToArgb());
	}
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		try {
			Scripting.ChangeBlipDisplay(pHandle,(int)BlipDisplay.Hidden);
		} catch {
		}
		try {
			Scripting.RemoveBlip(pHandle);
		} catch {
		}
	}
    public static Blip AddBlip(GTA.Pickup Target) {
		if (!Target.Exists()) { throw new NonExistingObjectException(); };
		int b;
		Scripting.AddBlipForPickup(Target.Handle,out b);
		if (b == 0) return null;
		return ContentCache.GetBlip(b, true);
	}
    public static Blip AddBlip(GTA.Object Target) {
		if (!Target.Exists()) { throw new NonExistingObjectException(); };
		int b;
		Scripting.AddBlipForObject(Target.Handle,out b);
		if (b == 0) return null;
		return ContentCache.GetBlip(b, true);
	}
    public static Blip AddBlip(GTA.Vector3 Target) {
		int b;
		Scripting.AddBlipForCoord(Target.X,Target.Y,Target.Z,out b);
		if (b == 0) return null;
		return ContentCache.GetBlip(b, true);
	}
    public static Blip AddBlip(GTA.Vehicle Target) {
		if (!Target.Exists()) { throw new NonExistingObjectException(); };
		int b;
		Scripting.AddBlipForCar(Target.Handle,out b);
		if (b == 0) return null;
		return ContentCache.GetBlip(b, true);
	}
    public static Blip AddBlip(GTA.Ped Target) {
		if (!Target.Exists()) { throw new NonExistingObjectException(); };
		int b;
		Scripting.AddBlipForChar(Target.Handle,out b);
		if (b == 0) return null;
		return ContentCache.GetBlip(b, true);
	}
    public static Blip AddBlipContact(GTA.Vector3 Target) {
		int b;
		Scripting.AddBlipForContact(Target.X,Target.Y,Target.Z,out b);
		if (b == 0) return null;
		return ContentCache.GetBlip(b, true);
	}
    public static Blip[] GetAllBlipsOfType(BlipType type) {
		int t = (int)type;
		List<Blip> res = new List<Blip>();
		int b = Scripting.GetFirstBlipInfoId(t);
		while (b != 0) {
			if (Scripting.DoesBlipExist(b)) {
				res.Add(ContentCache.GetBlip(b, false));
			}
			b = Scripting.GetNextBlipInfoId(t);
		}
		return res.ToArray();
	}
  }
}
namespace GTA {
  public partial class Camera : GTA.@base.HandleObject, GTA.@base.iPositioned, GTA.@base.iRotatable, GTA.@base.iDeletable {
    internal Camera(int Handle) : base(Handle) {
	}
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		try {
			return Scripting.DoesCamExist(pHandle);
		} catch {
			return false;
		}
	}
    public Camera() : base(0) {
		int c;
		Scripting.CreateCam(14,out c);
		pHandle = c;
		ContentCache.AddCamera(this, true);
		Deactivate();
	}
    public virtual Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetCamPos(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCamPos(pHandle,value.X,value.Y,value.Z);
	} }
    public Vector3 Rotation { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetCamRot(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCamRot(pHandle,value.X,value.Y,value.Z);
	} }
    public virtual Vector3 Direction { get {
		return Helper.RotationToDirection(Rotation);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Rotation = Helper.DirectionToRotation(value, Rotation.Y);
	} }
    public virtual float Heading { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Rotation.Z;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Vector3 rot = Rotation;
		rot.Z = value;
		Rotation = rot;
	} }
    public float Roll { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Rotation.Y;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Vector3 rot = Rotation;
		rot.Y = value;
		Rotation = rot;
	} }
    public float FOV { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float fov;
		Scripting.GetCamFov(pHandle,out fov);
		return fov;
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCamFov(pHandle,value);
	} }
    public bool isActive { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCamActive(pHandle);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value)
			Activate();
		else
			Deactivate();
	} }
    public float DrunkEffectIntensity { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (value <= 0.0001f)
			Scripting.SetDrunkCam(pHandle, 0.0f, 0);
		else
			Scripting.SetDrunkCam(pHandle, value, int.MaxValue);
	} }
    public void Activate() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		int handle = pHandle;
		Scripting.ActivateScriptedCams(1,1);
		Scripting.BeginCamCommands(out handle);
		Scripting.SetCamActive(pHandle,true);
		Scripting.SetCamPropagate(pHandle,true);
	}
    public void Deactivate() {
		if (!this.Exists()) return ;
		int handle = pHandle;
		Scripting.SetCamActive(pHandle,false);
		Scripting.SetCamPropagate(pHandle,false);
		Scripting.EndCamCommands(out handle);
		Scripting.ActivateScriptedCams(0,0);
	}
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		if (isActive) Deactivate();
		Scripting.DestroyCam(pHandle);
	}
    public bool isSphereVisible(Vector3 Position, float Radius) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.CamIsSphereVisible(pHandle, Position.X, Position.Y, Position.Z, Radius);
	}
    public void TargetPed(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCamTargetPed(pHandle,ped.Handle);
	}
    public void LookAt(GTA.Object obj_) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!obj_.Exists()) { throw new NonExistingObjectException(); };
		Scripting.PointCamAtObject(pHandle, obj_.Handle);
	}
    public void LookAt(Vehicle vehicle) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		Scripting.PointCamAtVehicle(pHandle, vehicle.Handle);
	}
    public void LookAt(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		Scripting.PointCamAtPed(pHandle, ped.Handle);
	}
    public void LookAt(Vector3 Position) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.PointCamAtCoord(pHandle, Position.X, Position.Y, Position.Z);
	}
  }
}
namespace GTA {
  public partial class Checkpoint {
    private System.Drawing.Color pColor;
    private bool bVisible;
    private float pDiameter;
    private Vector3 pPosition;
    private void PerFrameDrawing(object sender, EventArgs e) {
		World.DrawCheckpoint(pPosition, pDiameter, pColor);
	}
    public bool Visible { get {
				return bVisible;
			} set {
		if (bVisible == value) return;
		if (value) 
			Script.cur.PerFrameScriptDrawing += new EventHandler(PerFrameDrawing);
		else
			Script.cur.PerFrameScriptDrawing -= new EventHandler(PerFrameDrawing);
		bVisible = value;
	} }
    public Checkpoint(Vector3 Position, System.Drawing.Color Color, float Diameter) {
			bVisible = false;
			pColor = Color;
			pDiameter = Diameter;
			pPosition = Position;
			Visible = true;
		}
    public Checkpoint() {
			bVisible = false;
			pColor = System.Drawing.Color.White;
			pDiameter = 3.0F;
			pPosition = new Vector3();
		}
    public void Disable() {
			Visible = false;
		}
    public System.Drawing.Color Color { get {
				return pColor;
			} set {
				pColor = value;
			} }
    public Vector3 Position { get {
				return pPosition;
			} set {
				pPosition = value;
			} }
    public float Diameter { get {
				return pDiameter;
			} set {
				pDiameter = value;
			} }
  }
}
namespace GTA {
  public partial class Pickup : GTA.@base.HandleObject, GTA.@base.iPositioned, GTA.@base.iInteriorObject, GTA.@base.iDeletable {
    internal Pickup(int Handle) : base(Handle) {
	}
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		try {
			return Scripting.DoesPickupExist(pHandle);
		} catch {
			return false;
		}
	}
    public virtual Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetPickupCoordinates(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		throw new NotImplementedException("It is not possible to change a pickup position");
	} }
    public virtual Room CurrentRoom { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		
		int rk;
		
		Scripting.GetRoomKeyFromPickup(pHandle,out rk);
		return new Room((int)(rk),(int)(0));
	} set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.AddPickupToInteriorRoomByKey(pHandle,(int)(value.RoomKey));
	} }
    public bool CollectableByCar { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetPickupCollectableByCar(pHandle,value);
	} }
    public bool HasBeenCollected { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.HasPickupBeenCollected(pHandle);
	} }
    public void GiveToPed(Ped ped) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		Scripting.GivePedPickupObject(ped.Handle, pHandle, true);
	}
    public Blip AttachBlip() {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		return Blip.AddBlip(this);
	}
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		Scripting.RemovePickup(pHandle);
	}
    public static GTA.Pickup CreatePickup(Vector3 Position, GTA.Model Model, PickupType Type, Vector3 Rotation) {
		if (!Model.LoadToMemoryNow()) return null;
		int res = 0;
		Scripting.CreatePickupRotate(Model.Hash, (int)Type, 0, Position.X, Position.Y, Position.Z, Rotation.X, Rotation.Y, Rotation.Z, out res);
		Model.AllowDisposeFromMemory();
		if (res == 0) return null;
		return ContentCache.GetPickup(res);
	}
    public static GTA.Pickup CreatePickup(Vector3 Position, GTA.Model Model, PickupType Type) {
		if (!Model.LoadToMemoryNow()) return null;
		int res = 0;
		Scripting.CreatePickup(Model.Hash, (int)Type, Position.X, Position.Y, Position.Z, out res, false);
		Model.AllowDisposeFromMemory();
		if (res == 0) return null;
		return ContentCache.GetPickup(res);
	}
    public static GTA.Pickup CreateWeaponPickup(Vector3 Position, GTA.Weapon Weapon, int Ammo, Vector3 Rotation) {
		GTA.Model model = Model.GetWeaponModel(Weapon);
		if (!model.LoadToMemoryNow()) return null;
		int res = 0;
		Scripting.CreatePickupRotate(model.Hash, (int)PickupType.Weapon, Ammo, Position.X, Position.Y, Position.Z, Rotation.X, Rotation.Y, Rotation.Z, out res);
		model.AllowDisposeFromMemory();
		if (res == 0) return null;
		return ContentCache.GetPickup(res);
	}
    public static GTA.Pickup CreateWeaponPickup(Vector3 Position, GTA.Weapon Weapon, int Ammo) {
		GTA.Model model = Model.GetWeaponModel(Weapon);
		if (!model.LoadToMemoryNow()) return null;
		int res = 0;
		Scripting.CreatePickupWithAmmo(model.Hash, (int)PickupType.Weapon, Ammo, Position.X, Position.Y, Position.Z, out res);
		model.AllowDisposeFromMemory();
		if (res == 0) return null;
		return ContentCache.GetPickup(res);
	}
    public static GTA.Pickup CreateMoneyPickup(Vector3 Position, int MoneyAmount) {
		int res = 0;
		Scripting.CreateMoneyPickup(Position.X, Position.Y, Position.Z, MoneyAmount, true, out res);
		if (res == 0) return null;
		return ContentCache.GetPickup(res);
	}
  }
}
namespace GTA {
  public partial struct Model {
    private int pHash;
    private string pName;
    internal void LoadToMemory() {
		if (pHash == 0) return;
		try {
		   Scripting.RequestModel((int)pHash);
		} catch { }
	}
    internal bool LoadToMemoryNow(int timeout) {
		if (pHash == 0) return false;
		try {
			Scripting.RequestModel((int)pHash);
			if (isInMemory) return true;

			if (Game.CanWaitNow) {

				DateTime maxtime;
				if (timeout >= 0)
					maxtime = DateTime.Now + new TimeSpan(0,0,0,0,timeout);
				else
					maxtime = DateTime.MaxValue;

				while (!isInMemory) {
					Game.WaitInCurrentScript(0);
					Scripting.RequestModel((int)pHash);
					if (DateTime.Now > maxtime) return false;
				}

			} else {
				return false;
			}
		} catch { return false; }
		return true;
	}
    internal bool LoadToMemoryNow() { return LoadToMemoryNow(1000); }
    internal void LoadCollisionDataToMemory() {
		if (pHash == 0) return;
		try {
		   Scripting.RequestCollisionForModel((int)pHash);
		} catch { }
	}
    internal bool LoadCollisionDataToMemoryNow(int timeout) {
		if (pHash == 0) return false;
		try {
			Scripting.RequestCollisionForModel((int)pHash);
			if (isCollisionDataInMemory) return true;

			if (Game.CanWaitNow) {

				DateTime maxtime;
				if (timeout >= 0)
					maxtime = DateTime.Now + new TimeSpan(0,0,0,0,timeout);
				else
					maxtime = DateTime.MaxValue;

				while (!isCollisionDataInMemory) {
					Game.WaitInCurrentScript(0);
					Scripting.RequestCollisionForModel((int)pHash);
					if (DateTime.Now > maxtime) return false;
				}

			} else {
				return false;
			}
		} catch { return false; }
		return true;
	}
    internal bool LoadCollisionDataToMemoryNow() { return LoadCollisionDataToMemoryNow(1000); }
    internal void AllowDisposeFromMemory() {
		if (pHash == 0) return;
		Scripting.MarkModelAsNoLongerNeeded((int)pHash);
	}
    public int Handle { get {
		return (int)(pHash);
	} }
    internal bool isCollisionDataInMemory { get {
		return Scripting.HasCollisionForModelLoaded((int)pHash);
	} }
    public Model(int Hash) {
		pHash = Hash;
		pName = String.Empty;
	}
    public Model(UInt32 Hash) {
		pHash = (int)(Hash);
		pName = String.Empty;
	}
    public Model(string ModelName) {
		pName = ModelName;
		string ptr = (ModelName);
		try {
			pHash = (int)(Scripting.GetHashKey(ptr)); 
		} finally {
			
		}
	}
    public static Model Null { get {
				return new Model(0);
			} }
    public int Hash { get {
		return pHash;
	} }
    public bool isInMemory { get {
		try {
			return Scripting.HasModelLoaded((int)pHash);
		} catch {
			return false;
		}
	} }
    public bool isValid { get {
		if (pHash == 0) return false;
		try {
			Scripting.HasModelLoaded((int)pHash); 
			return true;
		} catch {
			return false;
		}
	} }
    public bool isBike { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelABike((int)pHash);
	} }
    public bool isBoat { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelABoat((int)pHash);
	} }
    public bool isCar { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelACar((int)pHash);
	} }
    public bool isHelicopter { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelAHeli((int)pHash);
	} }
    public bool isPed { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelAPed((int)pHash);
	} }
    public bool isPlane { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelAPlane((int)pHash);
	} }
    public bool isTrain { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelATrain((int)pHash);
	} }
    public bool isVehicle { get {
		if (pHash == 0) return false;
		return Scripting.IsThisModelAVehicle((int)pHash);
	} }
    public void GetDimensions(ref GTA.Vector3 MinVector, ref GTA.Vector3 MaxVector) {
		Vector3 v1 = new Vector3(), v2 = new Vector3();
		v1.X=0.0f; v1.Y=0.0f; v1.Z=0.0f;
		v2.X=0.0f; v2.Y=0.0f; v2.Z=0.0f;
		Scripting.GetModelDimensions((int)pHash, out v1, out v2);
		MinVector.X = v1.X; MinVector.Y = v1.Y; MinVector.Z = v1.Z;
		MaxVector.X = v2.X; MaxVector.Y = v2.Y; MaxVector.Z = v2.Z;
	}
    public GTA.Vector3 GetDimensions() {
		Vector3 v1 = new Vector3(), v2 = new Vector3();
		v1.X=0.0f; v1.Y=0.0f; v1.Z=0.0f;
		v2.X=0.0f; v2.Y=0.0f; v2.Z=0.0f;
		Scripting.GetModelDimensions((int)pHash, out v1, out v2);
		return new GTA.Vector3(v2.X - v1.X, v2.Y - v1.Y, v2.Z - v1.Z);
	}
    public static Model BasicCopModel { get {
		int val;
		Scripting.GetCurrentBasicCopModel(out val);
		return new Model( (int)val );
	} }
    public static Model CurrentCopModel { get {
		int val;
		Scripting.GetCurrentCopModel(out val);
		return new Model( (int)val );
	} }
    public static Model BasicPoliceCarModel { get {
		int val;
		Scripting.GetCurrentBasicPoliceCarModel(out val);
		return new Model( (int)val );
	} }
    public static Model CurrentPoliceCarModel { get {
		int val;
		Scripting.GetCurrentPoliceCarModel(out val);
		return new Model( (int)val );
	} }
    public static Model TaxiCarModel { get {
		int val;
		Scripting.GetCurrentTaxiCarModel(out val);
		return new Model( (int)val );
	} }
    public static Model GetWeaponModel(GTA.Weapon weapon) {
		int val;
		Scripting.GetWeaponTypeModel((int)weapon, out val);
		return new Model( (int)val );
	}
    public static bool operator ==(Model left, Model right) {
		return (left.pHash == right.pHash);
	}
    public static bool operator !=(Model left, Model right) {
		return !(left == right);
	}
    public static implicit operator Model(string source) {
		return new Model(source);
	}
    public static implicit operator Model(int source) {
		return new Model(source);
	}
    public static implicit operator Model(UInt32 source) {
		return new Model(source);
	}
    public static Model FromString(string str_) {
		return Helper.StringToModel(str_, new Model(0));
	}
    public override string ToString() {
		if (((object)(pName) == null) || (pName.Length == 0))
			return ("0x"+Helper.ToHex(pHash));
		else
			return pName;
	}
  }
}
namespace GTA {
  public partial struct Room {
    private int pRoomKey;
    private int pInteriorID;
    internal Room(int RoomKey, int InteriorID) {
			pRoomKey = RoomKey;
			pInteriorID = InteriorID;
		}
    internal int RoomKey { get {
				return pRoomKey;
			} }
    internal int InteriorID { get {
				return pInteriorID;
			} }
    public static bool operator ==(Room left, Room right) {
		return ( (left.RoomKey == right.RoomKey) && (left.InteriorID == right.InteriorID) );
	}
    public static bool operator !=(Room left, Room right) {
		return !(left == right);
	}
    public static Room FromString(string StringID) {
		if ((object)(StringID) == null) return new Room(0,0);
		string[] vals = StringID.Trim().Split('_');
		if ((vals.Length != 3) || (vals[0] != "R")) return new Room(0,0);
		return new Room(Helper.HexToInteger(vals[1]), Helper.HexToInteger(vals[2]));
	}
    public override string ToString() {
		return ( "R_" + Helper.ToHex(pRoomKey) + "_" + Helper.ToHex(pInteriorID) );
	}
  }
}
namespace GTA {
  public partial struct Vector2 : System.IEquatable<Vector2> {
    public float X;
    public float Y;
    public Vector2(float x, float y) {
		X = x;
		Y = y;
	}
    public float Length() {
		return (float)( Math.Sqrt( (X * X) + (Y * Y) ) );
	}
    public void Normalize() {
		float length = Length();
		if( length == 0 )
			return;
		float num = 1 / length;
		X *= num;
		Y *= num;
	}
    public static Vector2 Add(Vector2 left, Vector2 right) {
		return new Vector2( left.X + right.X, left.Y + right.Y );
	}
    public static Vector2 Subtract(Vector2 left, Vector2 right) {
		return new Vector2( left.X - right.X, left.Y - right.Y );
	}
    public static Vector2 Multiply(Vector2 value, float scale) {
		return new Vector2( value.X * scale, value.Y * scale );
	}
    public static Vector2 Modulate(Vector2 left, Vector2 right) {
		return new Vector2( left.X * right.X, left.Y * right.Y );
	}
    public static Vector2 Divide(Vector2 value, float scale) {
		return new Vector2( value.X / scale, value.Y / scale );
	}
    public static Vector2 Negate(Vector2 value) {
		return new Vector2( -value.X, -value.Y );
	}
    public static Vector2 Clamp(Vector2 value, Vector2 min, Vector2 max) {
		float x = value.X;
		x = (x > max.X) ? max.X : x;
		x = (x < min.X) ? min.X : x;

		float y = value.Y;
		y = (y > max.Y) ? max.Y : y;
		y = (y < min.Y) ? min.Y : y;

		return new Vector2( x, y );
	}
    public static Vector2 Lerp(Vector2 start, Vector2 end, float factor) {
		Vector2 vector = new Vector2();

		vector.X = start.X + ((end.X - start.X) * factor);
		vector.Y = start.Y + ((end.Y - start.Y) * factor);

		return vector;
	}
    public static float Distance(Vector2 value1, Vector2 value2) {
		float x = value1.X - value2.X;
		float y = value1.Y - value2.Y;

		return (float)( Math.Sqrt( (x * x) + (y * y) ) );
	}
    public static float Dot(Vector2 left, Vector2 right) {
		return (left.X * right.X + left.Y * right.Y);
	}
    public static Vector2 Normalize(Vector2 vector) {
		vector.Normalize();
		return vector;
	}
    public static Vector4 Transform(Vector2 vector, Matrix transform) {
		Vector4 result = new Vector4();

		result.X = (vector.X * transform.M11) + (vector.Y * transform.M21) + transform.M41;
		result.Y = (vector.X * transform.M12) + (vector.Y * transform.M22) + transform.M42;
		result.Z = (vector.X * transform.M13) + (vector.Y * transform.M23) + transform.M43;
		result.W = (vector.X * transform.M14) + (vector.Y * transform.M24) + transform.M44;

		return result;
	}
    public static Vector4 Transform(Vector2 value, Quaternion rotation) {
		Vector4 vector = new Vector4();
		float x = rotation.X + rotation.X;
		float y = rotation.Y + rotation.Y;
		float z = rotation.Z + rotation.Z;
		float wx = rotation.W * x;
		float wy = rotation.W * y;
		float wz = rotation.W * z;
		float xx = rotation.X * x;
		float xy = rotation.X * y;
		float xz = rotation.X * z;
		float yy = rotation.Y * y;
		float yz = rotation.Y * z;
		float zz = rotation.Z * z;

		vector.X = ((value.X * ((1.0f - yy) - zz)) + (value.Y * (xy - wz)));
		vector.Y = ((value.X * (xy + wz)) + (value.Y * ((1.0f - xx) - zz)));
		vector.Z = ((value.X * (xz - wy)) + (value.Y * (yz + wx)));
		vector.W = 1.0f;

		return vector;
	}
    public static Vector2 TransformCoordinate(Vector2 coord, Matrix transform) {
		Vector4 vector = new Vector4();

		vector.X = (coord.X * transform.M11) + (coord.Y * transform.M21) + transform.M41;
		vector.Y = (coord.X * transform.M12) + (coord.Y * transform.M22) + transform.M42;
		vector.Z = (coord.X * transform.M13) + (coord.Y * transform.M23) + transform.M43;
		vector.W = 1 / ((coord.X * transform.M14) + (coord.Y * transform.M24) + transform.M44);

		return new Vector2( vector.X * vector.W, vector.Y * vector.W );
	}
    public static Vector2 TransformNormal(Vector2 normal, Matrix transform) {
		Vector2 vector = new Vector2();

		vector.X = (normal.X * transform.M11) + (normal.Y * transform.M21);
		vector.Y = (normal.X * transform.M12) + (normal.Y * transform.M22);

		return vector;
	}
    public static Vector2 Minimize(Vector2 left, Vector2 right) {
		Vector2 vector = new Vector2();
		vector.X = (left.X < right.X) ? left.X : right.X;
		vector.Y = (left.Y < right.Y) ? left.Y : right.Y;
		return vector;
	}
    public static Vector2 Maximize(Vector2 left, Vector2 right) {
		Vector2 vector = new Vector2();
		vector.X = (left.X > right.X) ? left.X : right.X;
		vector.Y = (left.Y > right.Y) ? left.Y : right.Y;
		return vector;
	}
    public static Vector2 operator +(Vector2 left, Vector2 right) {
		return new Vector2( left.X + right.X, left.Y + right.Y );
	}
    public static Vector2 operator -(Vector2 left, Vector2 right) {
		return new Vector2( left.X - right.X, left.Y - right.Y );
	}
    public static Vector2 operator -(Vector2 value) {
		return new Vector2( -value.X, -value.Y );
	}
    public static Vector2 operator *(Vector2 value, float scale) {
		return new Vector2( value.X * scale, value.Y * scale );
	}
    public static Vector2 operator *(float scale, Vector2 vec) {
		return vec * scale;
	}
    public static Vector2 operator /(Vector2 value, float scale) {
		return new Vector2( value.X / scale, value.Y / scale );
	}
    public static bool operator ==(Vector2 left, Vector2 right) {
		return Vector2.Equals( left, right );
	}
    public static bool operator !=(Vector2 left, Vector2 right) {
		return !Vector2.Equals( left, right );
	}
    public override string ToString() {
		return String.Format( CultureInfo.CurrentCulture, "X:{0} Y:{1}", X.ToString(CultureInfo.CurrentCulture), Y.ToString(CultureInfo.CurrentCulture) );
	}
    public override int GetHashCode() {
		return X.GetHashCode() + Y.GetHashCode();
	}
    public override bool Equals(object value) {
		if( value == null )
			return false;

		if( value.GetType() != GetType() )
			return false;

		return Equals( (Vector2)( value ) );
	}
    public bool Equals(Vector2 value) {
		return ( X == value.X && Y == value.Y );
	}
    public static bool Equals(ref Vector2 value1, ref Vector2 value2) {
		return ( value1.X == value2.X && value1.Y == value2.Y );
	}
  }
}
namespace GTA {
  public partial struct Vector3 {
    internal float LengthSquared() {
		return (X * X) + (Y * Y) + (Z * Z);
	}
    public float X;
    public float Y;
    public float Z;
    public Vector3(Vector2 value, float z) {
		X = value.X;
		Y = value.Y;
		Z = z;
	}
    public Vector3(float x, float y, float z) {
		X = x;
		Y = y;
		Z = z;
	}
    public float Length() {
		return (float)( Math.Sqrt((X*X)+(Y*Y)+(Z*Z)) );
	}
    public void Normalize() {
		float length = Length();
		if(length == 0) return;
		float num = 1 / length;
		X *= num;
		Y *= num;
		Z *= num;
	}
    public static Vector3 Add(Vector3 left, Vector3 right) {
		return new Vector3( left.X + right.X, left.Y + right.Y, left.Z + right.Z );
	}
    public static Vector3 Subtract(Vector3 left, Vector3 right) {
		return new Vector3( left.X - right.X, left.Y - right.Y, left.Z - right.Z );
	}
    public static Vector3 Multiply(Vector3 value, float scale) {
		return new Vector3( value.X * scale, value.Y * scale, value.Z * scale );
	}
    public static Vector3 Modulate(Vector3 left, Vector3 right) {
		return new Vector3( left.X * right.X, left.Y * right.Y, left.Z * right.Z );
	}
    public static Vector3 Divide(Vector3 value, float scale) {
		return new Vector3( value.X / scale, value.Y / scale, value.Z / scale );
	}
    public static Vector3 Negate(Vector3 value) {
		return new Vector3( -value.X, -value.Y, -value.Z );
	}
    public static Vector3 Clamp(Vector3 value, Vector3 min, Vector3 max) {
		float x = value.X;
		x = (x > max.X) ? max.X : x;
		x = (x < min.X) ? min.X : x;

		float y = value.Y;
		y = (y > max.Y) ? max.Y : y;
		y = (y < min.Y) ? min.Y : y;

		float z = value.Z;
		z = (z > max.Z) ? max.Z : z;
		z = (z < min.Z) ? min.Z : z;

		return new Vector3( x, y, z );
	}
    public static Vector3 Lerp(Vector3 start, Vector3 end, float factor) {
		Vector3 vector = new Vector3();

		vector.X = start.X + ((end.X - start.X) * factor);
		vector.Y = start.Y + ((end.Y - start.Y) * factor);
		vector.Z = start.Z + ((end.Z - start.Z) * factor);

		return vector;
	}
    public static Vector3 Normalize(Vector3 vector) {
		vector.Normalize();
		return vector;
	}
    public static float Dot(Vector3 left, Vector3 right) {
		return (left.X * right.X + left.Y * right.Y + left.Z * right.Z);
	}
    public static Vector3 Cross(Vector3 left, Vector3 right) {
		Vector3 result = new Vector3();
		result.X = left.Y * right.Z - left.Z * right.Y;
		result.Y = left.Z * right.X - left.X * right.Z;
		result.Z = left.X * right.Y - left.Y * right.X;
		return result;
	}
    public static Vector3 Reflect(Vector3 vector, Vector3 normal) {
		Vector3 result = new Vector3();
		float dot = ((vector.X * normal.X) + (vector.Y * normal.Y)) + (vector.Z * normal.Z);

		result.X = vector.X - ((2.0f * dot) * normal.X);
		result.Y = vector.Y - ((2.0f * dot) * normal.Y);
		result.Z = vector.Z - ((2.0f * dot) * normal.Z);

		return result;
	}
    public static Vector4 Transform(Vector3 vector, Matrix transform) {
		Vector4 result = new Vector4();

		result.X = (((vector.X * transform.M11) + (vector.Y * transform.M21)) + (vector.Z * transform.M31)) + transform.M41;
		result.Y = (((vector.X * transform.M12) + (vector.Y * transform.M22)) + (vector.Z * transform.M32)) + transform.M42;
		result.Z = (((vector.X * transform.M13) + (vector.Y * transform.M23)) + (vector.Z * transform.M33)) + transform.M43;
		result.W = (((vector.X * transform.M14) + (vector.Y * transform.M24)) + (vector.Z * transform.M34)) + transform.M44;

		return result;
	}
    public static Vector4 Transform(Vector3 value, Quaternion rotation) {
		Vector4 vector = new Vector4();
		float x = rotation.X + rotation.X;
		float y = rotation.Y + rotation.Y;
		float z = rotation.Z + rotation.Z;
		float wx = rotation.W * x;
		float wy = rotation.W * y;
		float wz = rotation.W * z;
		float xx = rotation.X * x;
		float xy = rotation.X * y;
		float xz = rotation.X * z;
		float yy = rotation.Y * y;
		float yz = rotation.Y * z;
		float zz = rotation.Z * z;

		vector.X = ((value.X * ((1.0f - yy) - zz)) + (value.Y * (xy - wz))) + (value.Z * (xz + wy));
		vector.Y = ((value.X * (xy + wz)) + (value.Y * ((1.0f - xx) - zz))) + (value.Z * (yz - wx));
		vector.Z = ((value.X * (xz - wy)) + (value.Y * (yz + wx))) + (value.Z * ((1.0f - xx) - yy));
		vector.W = 1.0f;

		return vector;
	}
    public static Vector3 TransformCoordinate(Vector3 coord, Matrix transform) {
		Vector4 vector = new Vector4();

		vector.X = (((coord.X * transform.M11) + (coord.Y * transform.M21)) + (coord.Z * transform.M31)) + transform.M41;
		vector.Y = (((coord.X * transform.M12) + (coord.Y * transform.M22)) + (coord.Z * transform.M32)) + transform.M42;
		vector.Z = (((coord.X * transform.M13) + (coord.Y * transform.M23)) + (coord.Z * transform.M33)) + transform.M43;
		vector.W = 1 / ((((coord.X * transform.M14) + (coord.Y * transform.M24)) + (coord.Z * transform.M34)) + transform.M44);

		return new Vector3( vector.X * vector.W, vector.Y * vector.W, vector.Z * vector.W );
	}
    public static Vector3 TransformNormal(Vector3 normal, Matrix transform) {
		Vector3 vector = new Vector3();

		vector.X = ((normal.X * transform.M11) + (normal.Y * transform.M21)) + (normal.Z * transform.M31);
		vector.Y = ((normal.X * transform.M12) + (normal.Y * transform.M22)) + (normal.Z * transform.M32);
		vector.Z = ((normal.X * transform.M13) + (normal.Y * transform.M23)) + (normal.Z * transform.M33);

		return vector;
	}
    public static Vector3 Project(Vector3 vector, int x, int y, int width, int height, float minZ, float maxZ, Matrix worldViewProjection) {
		vector = Vector3.TransformCoordinate( vector, worldViewProjection );
		return new Vector3( ( ( 1.0f + vector.X ) * 0.5f * width ) + x, ( ( 1.0f - vector.Y ) * 0.5f * height ) + y, ( vector.Z * ( maxZ - minZ ) ) + minZ );
	}
    public static Vector3 Unproject(Vector3 vector, int x, int y, int width, int height, float minZ, float maxZ, Matrix worldViewProjection) {
		Vector3 v = new Vector3();
		Matrix matrix =	Matrix.Invert( worldViewProjection );

		v.X = ( ( ( vector.X - x ) / width ) * 2.0f ) - 1.0f;
		v.Y = -( ( ( ( vector.Y - y ) / height ) * 2.0f ) - 1.0f );
		v.Z = ( vector.Z - minZ ) / ( maxZ - minZ );

		return Vector3.TransformCoordinate( v, matrix );
	}
    public static Vector3 Minimize(Vector3 left, Vector3 right) {
		Vector3 vector = new Vector3();
		vector.X = (left.X < right.X) ? left.X : right.X;
		vector.Y = (left.Y < right.Y) ? left.Y : right.Y;
		vector.Z = (left.Z < right.Z) ? left.Z : right.Z;
		return vector;
	}
    public static Vector3 Maximize(Vector3 left, Vector3 right) {
		Vector3 vector = new Vector3();
		vector.X = (left.X > right.X) ? left.X : right.X;
		vector.Y = (left.Y > right.Y) ? left.Y : right.Y;
		vector.Z = (left.Z > right.Z) ? left.Z : right.Z;
		return vector;
	}
    public static Vector3 operator +(Vector3 left, Vector3 right) {
		return new Vector3( left.X + right.X, left.Y + right.Y, left.Z + right.Z );
	}
    public static Vector3 operator -(Vector3 left, Vector3 right) {
		return new Vector3( left.X - right.X, left.Y - right.Y, left.Z - right.Z );
	}
    public static Vector3 operator -(Vector3 value) {
		return new Vector3( -value.X, -value.Y, -value.Z );
	}
    public static Vector3 operator *(Vector3 value, float scale) {
		return new Vector3( value.X * scale, value.Y * scale, value.Z * scale );
	}
    public static Vector3 operator *(float scale, Vector3 vec) {
		return vec * scale;
	}
    public static Vector3 operator /(Vector3 value, float scale) {
		return new Vector3( value.X / scale, value.Y / scale, value.Z / scale );
	}
    public static bool operator ==(Vector3 left, Vector3 right) {
		return Vector3.Equals( left, right );
	}
    public static bool operator !=(Vector3 left, Vector3 right) {
		return !Vector3.Equals( left, right );
	}
    public override string ToString() {
		return String.Format( CultureInfo.InvariantCulture, "X:{0} Y:{1} Z:{2}", Helper.FloatToString(X), Helper.FloatToString(Y), Helper.FloatToString(Z) );
	}
    public override int GetHashCode() {
		return X.GetHashCode() + Y.GetHashCode() + Z.GetHashCode();
	}
    public override bool Equals(object value) {
		if( value == null )
			return false;

		if( value.GetType() != GetType() )
			return false;

		return Equals( (Vector3)( value ) );
	}
    public bool Equals(Vector3 value) {
		return ( X == value.X && Y == value.Y && Z == value.Z );
	}
    public static bool Equals(ref Vector3 value1, ref Vector3 value2) {
		return ( value1.X == value2.X && value1.Y == value2.Y && value1.Z == value2.Z );
	}
    public Vector3 Around(float Distance) {
		return new Vector3(X,Y,Z) + Vector3.RandomXY() * Distance;
	}
    public Vector3 ToGround() {
		return World.GetGroundPosition(new Vector3(X,Y,Z));
	}
    public float ToHeading() {
		return Helper.DirectionToHeading(new Vector3(X,Y,Z));
	}
    public float DistanceTo(Vector3 Position) {
		return (Position - new Vector3(X,Y,Z)).Length();
	}
    public float DistanceTo2D(Vector3 Position) {
		Position.Z = 0.0f;
		return (Position - new Vector3(X,Y,0.0f)).Length();
	}
    public static Vector3 RandomXYZ() {
		Vector3 v = new Vector3();
		v.X = (float)(Helper.Random.NextDouble() - 0.5);
		v.Y = (float)(Helper.Random.NextDouble() - 0.5);
		v.Z = (float)(Helper.Random.NextDouble() - 0.5);
		v.Normalize();
		return v;
	}
    public static Vector3 RandomXY() {
		Vector3 v = new Vector3();
		v.X = (float)(Helper.Random.NextDouble() - 0.5);
		v.Y = (float)(Helper.Random.NextDouble() - 0.5);
		v.Z = 0.0f;
		v.Normalize();
		return v;
	}
    public string ToString(string Seperator, int Digits) {
		return String.Format( CultureInfo.InvariantCulture, "{0}{3}{1}{3}{2}", Helper.FloatToString(X,Digits), Helper.FloatToString(Y,Digits), Helper.FloatToString(Z,Digits), Seperator );
	}
    public static Vector3 Zero { get { return new Vector3( 0.0f,  0.0f,  0.0f); } }
    public static Vector3 WorldUp { get { return new Vector3( 0.0f,  0.0f,  1.0f); } }
    public static Vector3 WorldDown { get { return new Vector3( 0.0f,  0.0f, -1.0f); } }
    public static Vector3 WorldNorth { get { return new Vector3( 0.0f,  1.0f,  0.0f); } }
    public static Vector3 WorldSouth { get { return new Vector3( 0.0f, -1.0f,  0.0f); } }
    public static Vector3 WorldEast { get { return new Vector3( 1.0f,  0.0f,  0.0f); } }
    public static Vector3 WorldWest { get { return new Vector3(-1.0f,  0.0f,  0.0f); } }
    public static Vector3 RelativeRight { get { return new Vector3( 1.0f,  0.0f,  0.0f); } }
    public static Vector3 RelativeLeft { get { return new Vector3(-1.0f,  0.0f,  0.0f); } }
    public static Vector3 RelativeFront { get { return new Vector3( 0.0f,  1.0f,  0.0f); } }
    public static Vector3 RelativeBack { get { return new Vector3( 0.0f, -1.0f,  0.0f); } }
    public static Vector3 RelativeTop { get { return new Vector3( 0.0f,  0.0f,  1.0f); } }
    public static Vector3 RelativeBottom { get { return new Vector3( 0.0f,  0.0f, -1.0f); } }
  }
}
namespace GTA {
  public partial struct Vector4 : System.IEquatable<Vector4> {
    public float X;
    public float Y;
    public float Z;
    public float W;
    public Vector4(Vector2 value, float z, float w) {
		X = value.X;
		Y = value.Y;
		Z = z;
		W = w;
	}
    public Vector4(Vector3 value, float w) {
		X = value.X;
		Y = value.Y;
		Z = value.Z;
		W = w;
	}
    public Vector4(float x, float y, float z, float w) {
		X = x;
		Y = y;
		Z = z;
		W = w;
	}
    public float Length() {
		return (float)( Math.Sqrt( (X * X) + (Y * Y) + (Z * Z) + (W * W) ) );
	}
    public void Normalize() {
		float length = Length();
		if( length == 0 )
			return;
		float num = 1 / length;
		X *= num;
		Y *= num;
		Z *= num;
		W *= num;
	}
    public static Vector4 Add(Vector4 left, Vector4 right) {
		return new Vector4( left.X + right.X, left.Y + right.Y, left.Z + right.Z, left.W + right.W );
	}
    public static Vector4 Subtract(Vector4 left, Vector4 right) {
		return new Vector4( left.X - right.X, left.Y - right.Y, left.Z - right.Z, left.W - right.W );
	}
    public static Vector4 Multiply(Vector4 value, float scale) {
		return new Vector4( value.X * scale, value.Y * scale, value.Z * scale, value.W * scale );
	}
    public static Vector4 Modulate(Vector4 left, Vector4 right) {
		return new Vector4( left.X * right.X, left.Y * right.Y, left.Z * right.Z, left.W * right.W );
	}
    public static Vector4 Divide(Vector4 value, float scale) {
		return new Vector4( value.X / scale, value.Y / scale, value.Z / scale, value.W / scale );
	}
    public static Vector4 Negate(Vector4 value) {
		return new Vector4( -value.X, -value.Y, -value.Z, -value.W );
	}
    public static Vector4 Clamp(Vector4 value, Vector4 min, Vector4 max) {
		float x = value.X;
		x = (x > max.X) ? max.X : x;
		x = (x < min.X) ? min.X : x;

		float y = value.Y;
		y = (y > max.Y) ? max.Y : y;
		y = (y < min.Y) ? min.Y : y;

		float z = value.Z;
		z = (z > max.Z) ? max.Z : z;
		z = (z < min.Z) ? min.Z : z;

		float w = value.W;
		w = (w > max.W) ? max.W : w;
		w = (w < min.W) ? min.W : w;

		return new Vector4( x, y, z, w );
	}
    public static Vector4 Lerp(Vector4 start, Vector4 end, float factor) {
		Vector4 vector = new Vector4();

		vector.X = start.X + ((end.X - start.X) * factor);
		vector.Y = start.Y + ((end.Y - start.Y) * factor);
		vector.Z = start.Z + ((end.Z - start.Z) * factor);
		vector.W = start.W + ((end.W - start.W) * factor);

		return vector;
	}
    public static float Distance(Vector4 value1, Vector4 value2) {
		float x = value1.X - value2.X;
		float y = value1.Y - value2.Y;
		float z = value1.Z - value2.Z;
		float w = value1.W - value2.W;

		return (float)( Math.Sqrt( (x * x) + (y * y) + (z * z) + (w * w) ) );
	}
    public static float Dot(Vector4 left, Vector4 right) {
		return (left.X * right.X + left.Y * right.Y + left.Z * right.Z + left.W * right.W);
	}
    public static Vector4 Normalize(Vector4 vector) {
		vector.Normalize();
		return vector;
	}
    public static Vector4 Transform(Vector4 vector, Matrix transform) {
		Vector4 result = new Vector4();

		result.X = (vector.X * transform.M11) + (vector.Y * transform.M21) + (vector.Z * transform.M31) + (vector.W * transform.M41);
		result.Y = (vector.X * transform.M12) + (vector.Y * transform.M22) + (vector.Z * transform.M32) + (vector.W * transform.M42);
		result.Z = (vector.X * transform.M13) + (vector.Y * transform.M23) + (vector.Z * transform.M33) + (vector.W * transform.M43);
		result.W = (vector.X * transform.M14) + (vector.Y * transform.M24) + (vector.Z * transform.M34) + (vector.W * transform.M44);

		return result;
	}
    public static Vector4 Transform(Vector4 value, Quaternion rotation) {
		Vector4 vector = new Vector4();
		float x = rotation.X + rotation.X;
		float y = rotation.Y + rotation.Y;
		float z = rotation.Z + rotation.Z;
		float wx = rotation.W * x;
		float wy = rotation.W * y;
		float wz = rotation.W * z;
		float xx = rotation.X * x;
		float xy = rotation.X * y;
		float xz = rotation.X * z;
		float yy = rotation.Y * y;
		float yz = rotation.Y * z;
		float zz = rotation.Z * z;

		vector.X = ((value.X * ((1.0f - yy) - zz)) + (value.Y * (xy - wz))) + (value.Z * (xz + wy));
		vector.Y = ((value.X * (xy + wz)) + (value.Y * ((1.0f - xx) - zz))) + (value.Z * (yz - wx));
		vector.Z = ((value.X * (xz - wy)) + (value.Y * (yz + wx))) + (value.Z * ((1.0f - xx) - yy));
		vector.W = value.W;

		return vector;
	}
    public static Vector4 Minimize(Vector4 left, Vector4 right) {
		Vector4 vector = new Vector4();
		vector.X = (left.X < right.X) ? left.X : right.X;
		vector.Y = (left.Y < right.Y) ? left.Y : right.Y;
		vector.Z = (left.Z < right.Z) ? left.Z : right.Z;
		vector.W = (left.W < right.W) ? left.W : right.W;
		return vector;
	}
    public static Vector4 Maximize(Vector4 left, Vector4 right) {
		Vector4 vector = new Vector4();
		vector.X = (left.X > right.X) ? left.X : right.X;
		vector.Y = (left.Y > right.Y) ? left.Y : right.Y;
		vector.Z = (left.Z > right.Z) ? left.Z : right.Z;
		vector.W = (left.W > right.W) ? left.W : right.W;
		return vector;
	}
    public static Vector4 operator +(Vector4 left, Vector4 right) {
		return new Vector4( left.X + right.X, left.Y + right.Y, left.Z + right.Z, left.W + right.W );
	}
    public static Vector4 operator -(Vector4 left, Vector4 right) {
		return new Vector4( left.X - right.X, left.Y - right.Y, left.Z - right.Z, left.W - right.W );
	}
    public static Vector4 operator -(Vector4 value) {
		return new Vector4( -value.X, -value.Y, -value.Z, -value.W );
	}
    public static Vector4 operator *(Vector4 value, float scale) {
		return new Vector4( value.X * scale, value.Y * scale, value.Z * scale, value.W * scale );
	}
    public static Vector4 operator *(float scale, Vector4 vec) {
		return vec * scale;
	}
    public static Vector4 operator /(Vector4 value, float scale) {
		return new Vector4( value.X / scale, value.Y / scale, value.Z / scale, value.W / scale );
	}
    public static bool operator ==(Vector4 left, Vector4 right) {
		return Vector4.Equals( left, right );
	}
    public static bool operator !=(Vector4 left, Vector4 right) {
		return !Vector4.Equals( left, right );
	}
    public override string ToString() {
		return String.Format( CultureInfo.CurrentCulture, "X:{0} Y:{1} Z:{2} W:{3}", X.ToString(CultureInfo.CurrentCulture), 
			Y.ToString(CultureInfo.CurrentCulture), Z.ToString(CultureInfo.CurrentCulture),
			W.ToString(CultureInfo.CurrentCulture) );
	}
    public override int GetHashCode() {
		return X.GetHashCode() + Y.GetHashCode() + Z.GetHashCode() + W.GetHashCode();
	}
    public override bool Equals(object value) {
		if( value == null )
			return false;

		if( value.GetType() != GetType() )
			return false;

		return Equals( (Vector4)( value ) );
	}
    public bool Equals(Vector4 value) {
		return ( X == value.X && Y == value.Y && Z == value.Z && W == value.W );
	}
    public static bool Equals(ref Vector4 value1, ref Vector4 value2) {
		return ( value1.X == value2.X && value1.Y == value2.Y && value1.Z == value2.Z && value1.W == value2.W );
	}
  }
}
namespace GTA {
  public partial struct Matrix : System.IEquatable<Matrix> {
    public float M11;
    public float M12;
    public float M13;
    public float M14;
    public float M21;
    public float M22;
    public float M23;
    public float M24;
    public float M31;
    public float M32;
    public float M33;
    public float M34;
    public float M41;
    public float M42;
    public float M43;
    public float M44;
    public static Matrix Identity { get {
		Matrix result = new Matrix();
		result.M11 = 1.0f;
		result.M22 = 1.0f;
		result.M33 = 1.0f;
		result.M44 = 1.0f;

		return result;
	} }
    public bool IsIdentity { get {
		if( M11 != 1.0f|| M22 != 1.0f || M33 != 1.0f || M44 != 1.0f )
			return false;

		if( M12 != 0.0f || M13 != 0.0f || M14 != 0.0f ||
			M21 != 0.0f || M23 != 0.0f || M24 != 0.0f ||
			M31 != 0.0f || M32 != 0.0f || M34 != 0.0f ||
			M41 != 0.0f || M42 != 0.0f || M43 != 0.0f )
			return false;

		return true;
	} }
    public float[] ToArray() {
		float[] result = new float[ 16 ] ;
		result[0] = M11;
		result[1] = M12;
		result[2] = M13;
		result[3] = M14;
		result[4] = M21;
		result[5] = M22;
		result[6] = M23;
		result[7] = M24;
		result[8] = M31;
		result[9] = M32;
		result[10] = M33;
		result[11] = M34;
		result[12] = M41;
		result[13] = M42;
		result[14] = M43;
		result[15] = M44;

		return result;
	}
    public void Invert() { throw new System.NotImplementedException(); }
    public float Determinant() {
		float temp1 = (M33 * M44) - (M34 * M43);
		float temp2 = (M32 * M44) - (M34 * M42);
		float temp3 = (M32 * M43) - (M33 * M42);
		float temp4 = (M31 * M44) - (M34 * M41);
		float temp5 = (M31 * M43) - (M33 * M41);
		float temp6 = (M31 * M42) - (M32 * M41);
		
		return ((((M11 * (((M22 * temp1) - (M23 * temp2)) + (M24 * temp3))) - (M12 * (((M21 * temp1) - 
			(M23 * temp4)) + (M24 * temp5)))) + (M13 * (((M21 * temp2) - (M22 * temp4)) + (M24 * temp6)))) - 
			(M14 * (((M21 * temp3) - (M22 * temp5)) + (M23 * temp6))));
	}
    public static Matrix Add(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 + right.M11;
		result.M12 = left.M12 + right.M12;
		result.M13 = left.M13 + right.M13;
		result.M14 = left.M14 + right.M14;
		result.M21 = left.M21 + right.M21;
		result.M22 = left.M22 + right.M22;
		result.M23 = left.M23 + right.M23;
		result.M24 = left.M24 + right.M24;
		result.M31 = left.M31 + right.M31;
		result.M32 = left.M32 + right.M32;
		result.M33 = left.M33 + right.M33;
		result.M34 = left.M34 + right.M34;
		result.M41 = left.M41 + right.M41;
		result.M42 = left.M42 + right.M42;
		result.M43 = left.M43 + right.M43;
		result.M44 = left.M44 + right.M44;
		return result;
	}
    public static Matrix Subtract(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 - right.M11;
		result.M12 = left.M12 - right.M12;
		result.M13 = left.M13 - right.M13;
		result.M14 = left.M14 - right.M14;
		result.M21 = left.M21 - right.M21;
		result.M22 = left.M22 - right.M22;
		result.M23 = left.M23 - right.M23;
		result.M24 = left.M24 - right.M24;
		result.M31 = left.M31 - right.M31;
		result.M32 = left.M32 - right.M32;
		result.M33 = left.M33 - right.M33;
		result.M34 = left.M34 - right.M34;
		result.M41 = left.M41 - right.M41;
		result.M42 = left.M42 - right.M42;
		result.M43 = left.M43 - right.M43;
		result.M44 = left.M44 - right.M44;
		return result;
	}
    public static Matrix Multiply(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = (left.M11 * right.M11) + (left.M12 * right.M21) + (left.M13 * right.M31) + (left.M14 * right.M41);
		result.M12 = (left.M11 * right.M12) + (left.M12 * right.M22) + (left.M13 * right.M32) + (left.M14 * right.M42);
		result.M13 = (left.M11 * right.M13) + (left.M12 * right.M23) + (left.M13 * right.M33) + (left.M14 * right.M43);
		result.M14 = (left.M11 * right.M14) + (left.M12 * right.M24) + (left.M13 * right.M34) + (left.M14 * right.M44);
		result.M21 = (left.M21 * right.M11) + (left.M22 * right.M21) + (left.M23 * right.M31) + (left.M24 * right.M41);
		result.M22 = (left.M21 * right.M12) + (left.M22 * right.M22) + (left.M23 * right.M32) + (left.M24 * right.M42);
		result.M23 = (left.M21 * right.M13) + (left.M22 * right.M23) + (left.M23 * right.M33) + (left.M24 * right.M43);
		result.M24 = (left.M21 * right.M14) + (left.M22 * right.M24) + (left.M23 * right.M34) + (left.M24 * right.M44);
		result.M31 = (left.M31 * right.M11) + (left.M32 * right.M21) + (left.M33 * right.M31) + (left.M34 * right.M41);
		result.M32 = (left.M31 * right.M12) + (left.M32 * right.M22) + (left.M33 * right.M32) + (left.M34 * right.M42);
		result.M33 = (left.M31 * right.M13) + (left.M32 * right.M23) + (left.M33 * right.M33) + (left.M34 * right.M43);
		result.M34 = (left.M31 * right.M14) + (left.M32 * right.M24) + (left.M33 * right.M34) + (left.M34 * right.M44);
		result.M41 = (left.M41 * right.M11) + (left.M42 * right.M21) + (left.M43 * right.M31) + (left.M44 * right.M41);
		result.M42 = (left.M41 * right.M12) + (left.M42 * right.M22) + (left.M43 * right.M32) + (left.M44 * right.M42);
		result.M43 = (left.M41 * right.M13) + (left.M42 * right.M23) + (left.M43 * right.M33) + (left.M44 * right.M43);
		result.M44 = (left.M41 * right.M14) + (left.M42 * right.M24) + (left.M43 * right.M34) + (left.M44 * right.M44);
		return result;
	}
    public static Matrix Multiply(Matrix left, float right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 * right;
		result.M12 = left.M12 * right;
		result.M13 = left.M13 * right;
		result.M14 = left.M14 * right;
		result.M21 = left.M21 * right;
		result.M22 = left.M22 * right;
		result.M23 = left.M23 * right;
		result.M24 = left.M24 * right;
		result.M31 = left.M31 * right;
		result.M32 = left.M32 * right;
		result.M33 = left.M33 * right;
		result.M34 = left.M34 * right;
		result.M41 = left.M41 * right;
		result.M42 = left.M42 * right;
		result.M43 = left.M43 * right;
		result.M44 = left.M44 * right;
		return result;
	}
    public static Matrix Divide(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 / right.M11;
		result.M12 = left.M12 / right.M12;
		result.M13 = left.M13 / right.M13;
		result.M14 = left.M14 / right.M14;
		result.M21 = left.M21 / right.M21;
		result.M22 = left.M22 / right.M22;
		result.M23 = left.M23 / right.M23;
		result.M24 = left.M24 / right.M24;
		result.M31 = left.M31 / right.M31;
		result.M32 = left.M32 / right.M32;
		result.M33 = left.M33 / right.M33;
		result.M34 = left.M34 / right.M34;
		result.M41 = left.M41 / right.M41;
		result.M42 = left.M42 / right.M42;
		result.M43 = left.M43 / right.M43;
		result.M44 = left.M44 / right.M44;
		return result;
	}
    public static Matrix Divide(Matrix left, float right) {
		Matrix result = new Matrix();
		float inv = 1.0f / right;

		result.M11 = left.M11 * inv;
		result.M12 = left.M12 * inv;
		result.M13 = left.M13 * inv;
		result.M14 = left.M14 * inv;
		result.M21 = left.M21 * inv;
		result.M22 = left.M22 * inv;
		result.M23 = left.M23 * inv;
		result.M24 = left.M24 * inv;
		result.M31 = left.M31 * inv;
		result.M32 = left.M32 * inv;
		result.M33 = left.M33 * inv;
		result.M34 = left.M34 * inv;
		result.M41 = left.M41 * inv;
		result.M42 = left.M42 * inv;
		result.M43 = left.M43 * inv;
		result.M44 = left.M44 * inv;
		return result;
	}
    public static Matrix Negate(Matrix matrix) {
		Matrix result = new Matrix();
		result.M11 = -matrix.M11;
		result.M12 = -matrix.M12;
		result.M13 = -matrix.M13;
		result.M14 = -matrix.M14;
		result.M21 = -matrix.M21;
		result.M22 = -matrix.M22;
		result.M23 = -matrix.M23;
		result.M24 = -matrix.M24;
		result.M31 = -matrix.M31;
		result.M32 = -matrix.M32;
		result.M33 = -matrix.M33;
		result.M34 = -matrix.M34;
		result.M41 = -matrix.M41;
		result.M42 = -matrix.M42;
		result.M43 = -matrix.M43;
		result.M44 = -matrix.M44;
		return result;
	}
    public static Matrix Lerp(Matrix value1, Matrix value2, float amount) {
		Matrix result = new Matrix();
		result.M11 = value1.M11 + ((value2.M11 - value1.M11) * amount);
		result.M12 = value1.M12 + ((value2.M12 - value1.M12) * amount);
		result.M13 = value1.M13 + ((value2.M13 - value1.M13) * amount);
		result.M14 = value1.M14 + ((value2.M14 - value1.M14) * amount);
		result.M21 = value1.M21 + ((value2.M21 - value1.M21) * amount);
		result.M22 = value1.M22 + ((value2.M22 - value1.M22) * amount);
		result.M23 = value1.M23 + ((value2.M23 - value1.M23) * amount);
		result.M24 = value1.M24 + ((value2.M24 - value1.M24) * amount);
		result.M31 = value1.M31 + ((value2.M31 - value1.M31) * amount);
		result.M32 = value1.M32 + ((value2.M32 - value1.M32) * amount);
		result.M33 = value1.M33 + ((value2.M33 - value1.M33) * amount);
		result.M34 = value1.M34 + ((value2.M34 - value1.M34) * amount);
		result.M41 = value1.M41 + ((value2.M41 - value1.M41) * amount);
		result.M42 = value1.M42 + ((value2.M42 - value1.M42) * amount);
		result.M43 = value1.M43 + ((value2.M43 - value1.M43) * amount);
		result.M44 = value1.M44 + ((value2.M44 - value1.M44) * amount);
		return result;
	}
    public static Matrix Billboard(Vector3 objectPosition, Vector3 cameraPosition, Vector3 cameraUpVector, Vector3 cameraForwardVector) {
		Matrix result = new Matrix();
		Vector3 difference = objectPosition - cameraPosition;
		Vector3 crossed = new Vector3();
		Vector3 final = new Vector3();

		float lengthSq = difference.LengthSquared();
		if (lengthSq < 0.0001f)
			difference = -cameraForwardVector;
		else
			difference *= (float)( 1.0f / Math.Sqrt( lengthSq ) );

		crossed = Vector3.Cross( cameraUpVector, difference );
		crossed.Normalize();
		final = Vector3.Cross( difference, crossed );

		result.M11 = final.X;
		result.M12 = final.Y;
		result.M13 = final.Z;
		result.M14 = 0.0f;
		result.M21 = crossed.X;
		result.M22 = crossed.Y;
		result.M23 = crossed.Z;
		result.M24 = 0.0f;
		result.M31 = difference.X;
		result.M32 = difference.Y;
		result.M33 = difference.Z;
		result.M34 = 0.0f;
		result.M41 = objectPosition.X;
		result.M42 = objectPosition.Y;
		result.M43 = objectPosition.Z;
		result.M44 = 1.0f;

		return result;
	}
    public static Matrix RotationX(float angle) {
		Matrix result = new Matrix();
		float cos = (float)( Math.Cos( (double)( angle ) ) );
		float sin = (float)( Math.Sin( (double)( angle ) ) );

		result.M11 = 1.0f;
		result.M12 = 0.0f;
		result.M13 = 0.0f;
		result.M14 = 0.0f;
		result.M21 = 0.0f;
		result.M22 = cos;
		result.M23 = sin;
		result.M24 = 0.0f;
		result.M31 = 0.0f;
		result.M32 = -sin;
		result.M33 = cos;
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;

		return result;
	}
    public static Matrix RotationY(float angle) {
		Matrix result = new Matrix();
		float cos = (float)( Math.Cos( (double)( angle ) ) );
		float sin = (float)( Math.Sin( (double)( angle ) ) );

		result.M11 = cos;
		result.M12 = 0.0f;
		result.M13 = -sin;
		result.M14 = 0.0f;
		result.M21 = 0.0f;
		result.M22 = 1.0f;
		result.M23 = 0.0f;
		result.M24 = 0.0f;
		result.M31 = sin;
		result.M32 = 0.0f;
		result.M33 = cos;
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;

		return result;
	}
    public static Matrix RotationZ(float angle) {
		Matrix result = new Matrix();
		float cos = (float)( Math.Cos( (double)( angle ) ) );
		float sin = (float)( Math.Sin( (double)( angle ) ) );

		result.M11 = cos;
		result.M12 = sin;
		result.M13 = 0.0f;
		result.M14 = 0.0f;
		result.M21 = -sin;
		result.M22 = cos;
		result.M23 = 0.0f;
		result.M24 = 0.0f;
		result.M31 = 0.0f;
		result.M32 = 0.0f;
		result.M33 = 1.0f;
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;

		return result;
	}
    public static Matrix RotationAxis(Vector3 axis, float angle) {
		if( axis.LengthSquared() != 1.0f )
			axis.Normalize();

		Matrix result = new Matrix();
		float x = axis.X;
		float y = axis.Y;
		float z = axis.Z;
		float cos = (float)( Math.Cos( (double)( angle ) ) );
		float sin = (float)( Math.Sin( (double)( angle ) ) );
		float xx = x * x;
		float yy = y * y;
		float zz = z * z;
		float xy = x * y;
		float xz = x * z;
		float yz = y * z;

		result.M11 = xx + (cos * (1.0f - xx));
		result.M12 = (xy - (cos * xy)) + (sin * z);
		result.M13 = (xz - (cos * xz)) - (sin * y);
		result.M14 = 0.0f;
		result.M21 = (xy - (cos * xy)) - (sin * z);
		result.M22 = yy + (cos * (1.0f - yy));
		result.M23 = (yz - (cos * yz)) + (sin * x);
		result.M24 = 0.0f;
		result.M31 = (xz - (cos * xz)) + (sin * y);
		result.M32 = (yz - (cos * yz)) - (sin * x);
		result.M33 = zz + (cos * (1.0f - zz));
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;

		return result;
	}
    public static Matrix RotationQuaternion(Quaternion quaternion) {
		Matrix result = new Matrix();

		float xx = quaternion.X * quaternion.X;
		float yy = quaternion.Y * quaternion.Y;
		float zz = quaternion.Z * quaternion.Z;
		float xy = quaternion.X * quaternion.Y;
		float zw = quaternion.Z * quaternion.W;
		float zx = quaternion.Z * quaternion.X;
		float yw = quaternion.Y * quaternion.W;
		float yz = quaternion.Y * quaternion.Z;
		float xw = quaternion.X * quaternion.W;
		result.M11 = 1.0f - (2.0f * (yy + zz));
		result.M12 = 2.0f * (xy + zw);
		result.M13 = 2.0f * (zx - yw);
		result.M14 = 0.0f;
		result.M21 = 2.0f * (xy - zw);
		result.M22 = 1.0f - (2.0f * (zz + xx));
		result.M23 = 2.0f * (yz + xw);
		result.M24 = 0.0f;
		result.M31 = 2.0f * (zx + yw);
		result.M32 = 2.0f * (yz - xw);
		result.M33 = 1.0f - (2.0f * (yy + xx));
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;

		return result;
	}
    public static Matrix RotationYawPitchRoll(float yaw, float pitch, float roll) {
		Quaternion quaternion =	Quaternion.RotationYawPitchRoll( yaw, pitch, roll );
		return RotationQuaternion( quaternion );
	}
    public static Matrix LookAtLH(Vector3 eye, Vector3 target, Vector3 up) { throw new System.NotImplementedException(); }
    public static Matrix LookAtRH(Vector3 eye, Vector3 target, Vector3 up) { throw new System.NotImplementedException(); }
    public static Matrix OrthoLH(float width, float height, float znear, float zfar) { throw new System.NotImplementedException(); }
    public static Matrix OrthoRH(float width, float height, float znear, float zfar) { throw new System.NotImplementedException(); }
    public static Matrix PerspectiveLH(float width, float height, float znear, float zfar) { throw new System.NotImplementedException(); }
    public static Matrix PerspectiveRH(float width, float height, float znear, float zfar) { throw new System.NotImplementedException(); }
    public static Matrix Scaling(float x, float y, float z) {
		Matrix result = new Matrix();
		result.M11 = x;
		result.M12 = 0.0f;
		result.M13 = 0.0f;
		result.M14 = 0.0f;
		result.M21 = 0.0f;
		result.M22 = y;
		result.M23 = 0.0f;
		result.M24 = 0.0f;
		result.M31 = 0.0f;
		result.M32 = 0.0f;
		result.M33 = z;
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;
		return result;
	}
    public static Matrix Scaling(Vector3 scaling) {
		Matrix result = new Matrix();
		result.M11 = scaling.X;
		result.M12 = 0.0f;
		result.M13 = 0.0f;
		result.M14 = 0.0f;
		result.M21 = 0.0f;
		result.M22 = scaling.Y;
		result.M23 = 0.0f;
		result.M24 = 0.0f;
		result.M31 = 0.0f;
		result.M32 = 0.0f;
		result.M33 = scaling.Z;
		result.M34 = 0.0f;
		result.M41 = 0.0f;
		result.M42 = 0.0f;
		result.M43 = 0.0f;
		result.M44 = 1.0f;
		return result;
	}
    public static Matrix Translation(float x, float y, float z) {
		Matrix result = new Matrix();
		result.M11 = 1.0f;
		result.M12 = 0.0f;
		result.M13 = 0.0f;
		result.M14 = 0.0f;
		result.M21 = 0.0f;
		result.M22 = 1.0f;
		result.M23 = 0.0f;
		result.M24 = 0.0f;
		result.M31 = 0.0f;
		result.M32 = 0.0f;
		result.M33 = 1.0f;
		result.M34 = 0.0f;
		result.M41 = x;
		result.M42 = y;
		result.M43 = z;
		result.M44 = 1.0f;
		return result;
	}
    public static Matrix Translation(Vector3 translation) {
		Matrix result = new Matrix();
		result.M11 = 1.0f;
		result.M12 = 0.0f;
		result.M13 = 0.0f;
		result.M14 = 0.0f;
		result.M21 = 0.0f;
		result.M22 = 1.0f;
		result.M23 = 0.0f;
		result.M24 = 0.0f;
		result.M31 = 0.0f;
		result.M32 = 0.0f;
		result.M33 = 1.0f;
		result.M34 = 0.0f;
		result.M41 = translation.X;
		result.M42 = translation.Y;
		result.M43 = translation.Z;
		result.M44 = 1.0f;
		return result;
	}
    public static Matrix Invert(Matrix mat) { throw new System.NotImplementedException(); }
    public static Matrix Transpose(Matrix mat) {
		Matrix result = new Matrix();
		result.M11 = mat.M11;
		result.M12 = mat.M21;
		result.M13 = mat.M31;
		result.M14 = mat.M41;
		result.M21 = mat.M12;
		result.M22 = mat.M22;
		result.M23 = mat.M32;
		result.M24 = mat.M42;
		result.M31 = mat.M13;
		result.M32 = mat.M23;
		result.M33 = mat.M33;
		result.M34 = mat.M43;
		result.M41 = mat.M14;
		result.M42 = mat.M24;
		result.M43 = mat.M34;
		result.M44 = mat.M44;
		return result;
	}
    public static Matrix AffineTransformation(float scaling, Vector3 rotationCenter, Quaternion rotation, Vector3 translation) { throw new System.NotImplementedException(); }
    public static Matrix AffineTransformation2D(float scaling, Vector2 rotationCenter, float rotation, Vector2 translation) { throw new System.NotImplementedException(); }
    public static Matrix Transformation(Vector3 scalingCenter, Quaternion scalingRotation, Vector3 scaling, Vector3 rotationCenter, Quaternion rotation, Vector3 translation) { throw new System.NotImplementedException(); }
    public static Matrix Transformation2D(Vector2 scalingCenter, float scalingRotation, Vector2 scaling, Vector2 rotationCenter, float rotation, Vector2 translation) { throw new System.NotImplementedException(); }
    public static Matrix operator -(Matrix matrix) {
		Matrix result = new Matrix();
		result.M11 = -matrix.M11;
		result.M12 = -matrix.M12;
		result.M13 = -matrix.M13;
		result.M14 = -matrix.M14;
		result.M21 = -matrix.M21;
		result.M22 = -matrix.M22;
		result.M23 = -matrix.M23;
		result.M24 = -matrix.M24;
		result.M31 = -matrix.M31;
		result.M32 = -matrix.M32;
		result.M33 = -matrix.M33;
		result.M34 = -matrix.M34;
		result.M41 = -matrix.M41;
		result.M42 = -matrix.M42;
		result.M43 = -matrix.M43;
		result.M44 = -matrix.M44;
		return result;
	}
    public static Matrix operator +(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 + right.M11;
		result.M12 = left.M12 + right.M12;
		result.M13 = left.M13 + right.M13;
		result.M14 = left.M14 + right.M14;
		result.M21 = left.M21 + right.M21;
		result.M22 = left.M22 + right.M22;
		result.M23 = left.M23 + right.M23;
		result.M24 = left.M24 + right.M24;
		result.M31 = left.M31 + right.M31;
		result.M32 = left.M32 + right.M32;
		result.M33 = left.M33 + right.M33;
		result.M34 = left.M34 + right.M34;
		result.M41 = left.M41 + right.M41;
		result.M42 = left.M42 + right.M42;
		result.M43 = left.M43 + right.M43;
		result.M44 = left.M44 + right.M44;
		return result;
	}
    public static Matrix operator -(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 - right.M11;
		result.M12 = left.M12 - right.M12;
		result.M13 = left.M13 - right.M13;
		result.M14 = left.M14 - right.M14;
		result.M21 = left.M21 - right.M21;
		result.M22 = left.M22 - right.M22;
		result.M23 = left.M23 - right.M23;
		result.M24 = left.M24 - right.M24;
		result.M31 = left.M31 - right.M31;
		result.M32 = left.M32 - right.M32;
		result.M33 = left.M33 - right.M33;
		result.M34 = left.M34 - right.M34;
		result.M41 = left.M41 - right.M41;
		result.M42 = left.M42 - right.M42;
		result.M43 = left.M43 - right.M43;
		result.M44 = left.M44 - right.M44;
		return result;
	}
    public static Matrix operator /(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 / right.M11;
		result.M12 = left.M12 / right.M12;
		result.M13 = left.M13 / right.M13;
		result.M14 = left.M14 / right.M14;
		result.M21 = left.M21 / right.M21;
		result.M22 = left.M22 / right.M22;
		result.M23 = left.M23 / right.M23;
		result.M24 = left.M24 / right.M24;
		result.M31 = left.M31 / right.M31;
		result.M32 = left.M32 / right.M32;
		result.M33 = left.M33 / right.M33;
		result.M34 = left.M34 / right.M34;
		result.M41 = left.M41 / right.M41;
		result.M42 = left.M42 / right.M42;
		result.M43 = left.M43 / right.M43;
		result.M44 = left.M44 / right.M44;
		return result;
	}
    public static Matrix operator /(Matrix left, float right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 / right;
		result.M12 = left.M12 / right;
		result.M13 = left.M13 / right;
		result.M14 = left.M14 / right;
		result.M21 = left.M21 / right;
		result.M22 = left.M22 / right;
		result.M23 = left.M23 / right;
		result.M24 = left.M24 / right;
		result.M31 = left.M31 / right;
		result.M32 = left.M32 / right;
		result.M33 = left.M33 / right;
		result.M34 = left.M34 / right;
		result.M41 = left.M41 / right;
		result.M42 = left.M42 / right;
		result.M43 = left.M43 / right;
		result.M44 = left.M44 / right;
		return result;
	}
    public static Matrix operator *(Matrix left, Matrix right) {
		Matrix result = new Matrix();
		result.M11 = (left.M11 * right.M11) + (left.M12 * right.M21) + (left.M13 * right.M31) + (left.M14 * right.M41);
		result.M12 = (left.M11 * right.M12) + (left.M12 * right.M22) + (left.M13 * right.M32) + (left.M14 * right.M42);
		result.M13 = (left.M11 * right.M13) + (left.M12 * right.M23) + (left.M13 * right.M33) + (left.M14 * right.M43);
		result.M14 = (left.M11 * right.M14) + (left.M12 * right.M24) + (left.M13 * right.M34) + (left.M14 * right.M44);
		result.M21 = (left.M21 * right.M11) + (left.M22 * right.M21) + (left.M23 * right.M31) + (left.M24 * right.M41);
		result.M22 = (left.M21 * right.M12) + (left.M22 * right.M22) + (left.M23 * right.M32) + (left.M24 * right.M42);
		result.M23 = (left.M21 * right.M13) + (left.M22 * right.M23) + (left.M23 * right.M33) + (left.M24 * right.M43);
		result.M24 = (left.M21 * right.M14) + (left.M22 * right.M24) + (left.M23 * right.M34) + (left.M24 * right.M44);
		result.M31 = (left.M31 * right.M11) + (left.M32 * right.M21) + (left.M33 * right.M31) + (left.M34 * right.M41);
		result.M32 = (left.M31 * right.M12) + (left.M32 * right.M22) + (left.M33 * right.M32) + (left.M34 * right.M42);
		result.M33 = (left.M31 * right.M13) + (left.M32 * right.M23) + (left.M33 * right.M33) + (left.M34 * right.M43);
		result.M34 = (left.M31 * right.M14) + (left.M32 * right.M24) + (left.M33 * right.M34) + (left.M34 * right.M44);
		result.M41 = (left.M41 * right.M11) + (left.M42 * right.M21) + (left.M43 * right.M31) + (left.M44 * right.M41);
		result.M42 = (left.M41 * right.M12) + (left.M42 * right.M22) + (left.M43 * right.M32) + (left.M44 * right.M42);
		result.M43 = (left.M41 * right.M13) + (left.M42 * right.M23) + (left.M43 * right.M33) + (left.M44 * right.M43);
		result.M44 = (left.M41 * right.M14) + (left.M42 * right.M24) + (left.M43 * right.M34) + (left.M44 * right.M44);
		return result;
	}
    public static Matrix operator *(Matrix left, float right) {
		Matrix result = new Matrix();
		result.M11 = left.M11 * right;
		result.M12 = left.M12 * right;
		result.M13 = left.M13 * right;
		result.M14 = left.M14 * right;
		result.M21 = left.M21 * right;
		result.M22 = left.M22 * right;
		result.M23 = left.M23 * right;
		result.M24 = left.M24 * right;
		result.M31 = left.M31 * right;
		result.M32 = left.M32 * right;
		result.M33 = left.M33 * right;
		result.M34 = left.M34 * right;
		result.M41 = left.M41 * right;
		result.M42 = left.M42 * right;
		result.M43 = left.M43 * right;
		result.M44 = left.M44 * right;
		return result;
	}
    public static Matrix operator *(float right, Matrix left) {
		return left * right;
	}
    public static bool operator ==(Matrix left, Matrix right) {
		return Matrix.Equals( left, right );
	}
    public static bool operator !=(Matrix left, Matrix right) {
		return !Matrix.Equals( left, right );
	}
    public override string ToString() {
		return String.Format( CultureInfo.CurrentCulture, "[[M11:{0} M12:{1} M13:{2} M14:{3}] [M21:{4} M22:{5} M23:{6} M24:{7}] [M31:{8} M32:{9} M33:{10} M34:{11}] [M41:{12} M42:{13} M43:{14} M44:{15}]]",
			M11.ToString(CultureInfo.CurrentCulture), M12.ToString(CultureInfo.CurrentCulture), M13.ToString(CultureInfo.CurrentCulture), M14.ToString(CultureInfo.CurrentCulture),
			M21.ToString(CultureInfo.CurrentCulture), M22.ToString(CultureInfo.CurrentCulture), M23.ToString(CultureInfo.CurrentCulture), M24.ToString(CultureInfo.CurrentCulture),
			M31.ToString(CultureInfo.CurrentCulture), M32.ToString(CultureInfo.CurrentCulture), M33.ToString(CultureInfo.CurrentCulture), M34.ToString(CultureInfo.CurrentCulture),
			M41.ToString(CultureInfo.CurrentCulture), M42.ToString(CultureInfo.CurrentCulture), M43.ToString(CultureInfo.CurrentCulture), M44.ToString(CultureInfo.CurrentCulture) );
	}
    public override int GetHashCode() {
		return M11.GetHashCode() + M12.GetHashCode() + M13.GetHashCode() + M14.GetHashCode() +
			   M21.GetHashCode() + M22.GetHashCode() + M23.GetHashCode() + M24.GetHashCode() +
			   M31.GetHashCode() + M32.GetHashCode() + M33.GetHashCode() + M34.GetHashCode() +
			   M41.GetHashCode() + M42.GetHashCode() + M43.GetHashCode() + M44.GetHashCode();
	}
    public override bool Equals(object value) {
		if( value == null )
			return false;

		if( value.GetType() != GetType() )
			return false;

		return Equals( (Matrix)( value ) );
	}
    public bool Equals(Matrix value) {
		return ( M11 == value.M11 && M12 == value.M12 && M13 == value.M13 && M14 == value.M14 &&
				 M21 == value.M21 && M22 == value.M22 && M23 == value.M23 && M24 == value.M24 &&
				 M31 == value.M31 && M32 == value.M32 && M33 == value.M33 && M34 == value.M34 &&
				 M41 == value.M41 && M42 == value.M42 && M43 == value.M43 && M44 == value.M44 );
	}
    public static bool Equals(ref Matrix value1, ref Matrix value2) {
		return ( value1.M11 == value2.M11 && value1.M12 == value2.M12 && value1.M13 == value2.M13 && value1.M14 == value2.M14 &&
				 value1.M21 == value2.M21 && value1.M22 == value2.M22 && value1.M23 == value2.M23 && value1.M24 == value2.M24 &&
				 value1.M31 == value2.M31 && value1.M32 == value2.M32 && value1.M33 == value2.M33 && value1.M34 == value2.M34 &&
				 value1.M41 == value2.M41 && value1.M42 == value2.M42 && value1.M43 == value2.M43 && value1.M44 == value2.M44 );
	}
  }
}
namespace GTA {
  public partial struct Quaternion {
    public float X;
    public float Y;
    public float Z;
    public float W;
    public Quaternion(float x, float y, float z, float w) {
		X = x;
		Y = y;
		Z = z;
		W = w;
	}
    public Quaternion(Vector3 value, float w) {
		X = value.X;
		Y = value.Y;
		Z = value.Z;
		W = w;
	}
    public static Quaternion Identity { get {
		Quaternion result = new Quaternion();
		result.X = 0.0f;
		result.Y = 0.0f;
		result.Z = 0.0f;
		result.W = 1.0f;
		return result;
	} }
    public Vector3 Axis { get {
		Quaternion q = this; q.Normalize(); float s = (float)Math.Sqrt(1.0 - q.W * q.W); return s < 0.0001f ? new Vector3(1f, 0f, 0f) : new Vector3(q.X / s, q.Y / s, q.Z / s);
	} }
    public float Angle { get {
		Quaternion q = this; q.Normalize(); return (float)(2.0 * Math.Acos(q.W));
	} }
    public float Length() {
		return (float)( Math.Sqrt( (X * X) + (Y * Y) + (Z * Z) + (W * W) ) );
	}
    public void Normalize() {
		float length = 1.0f / Length();
		X *= length;
		Y *= length;
		Z *= length;
		W *= length;
	}
    public void Conjugate() {
		X = -X;
		Y = -Y;
		Z = -Z;
	}
    public void Invert() {
		float lengthSq = 1.0f / ( (X * X) + (Y * Y) + (Z * Z) + (W * W) );
		X = -X * lengthSq;
		Y = -Y * lengthSq;
		Z = -Z * lengthSq;
		W = W * lengthSq;
	}
    public static Quaternion Add(Quaternion left, Quaternion right) {
		Quaternion result = new Quaternion();
		result.X = left.X + right.X;
		result.Y = left.Y + right.Y;
		result.Z = left.Z + right.Z;
		result.W = left.W + right.W;
		return result;
	}
    public static Quaternion Divide(Quaternion left, Quaternion right) {
		Quaternion result = new Quaternion();
		result.X = left.X / right.X;
		result.Y = left.Y / right.Y;
		result.Z = left.Z / right.Z;
		result.W = left.W / right.W;
		return result;
	}
    public static float Dot(Quaternion left, Quaternion right) {
		return (left.X * right.X) + (left.Y * right.Y) + (left.Z * right.Z) + (left.W * right.W); 
	}
    public static Quaternion Invert(Quaternion quaternion) {
		Quaternion result = new Quaternion();
		float lengthSq = 1.0f / ( (quaternion.X * quaternion.X) + (quaternion.Y * quaternion.Y) + (quaternion.Z * quaternion.Z) + (quaternion.W * quaternion.W) );

		result.X = -quaternion.X * lengthSq;
		result.Y = -quaternion.Y * lengthSq;
		result.Z = -quaternion.Z * lengthSq;
		result.W = quaternion.W * lengthSq;

		return result;
	}
    public static Quaternion Lerp(Quaternion left, Quaternion right, float amount) {
		Quaternion result = new Quaternion();
		float inverse = 1.0f - amount;
		float dot = (left.X * right.X) + (left.Y * right.Y) + (left.Z * right.Z) + (left.W * right.W); 

		if( dot >= 0.0f )
		{
			result.X = (inverse * left.X) + (amount * right.X);
			result.Y = (inverse * left.Y) + (amount * right.Y);
			result.Z = (inverse * left.Z) + (amount * right.Z);
			result.W = (inverse * left.W) + (amount * right.W);
		}
		else
		{
			result.X = (inverse * left.X) - (amount * right.X);
			result.Y = (inverse * left.Y) - (amount * right.Y);
			result.Z = (inverse * left.Z) - (amount * right.Z);
			result.W = (inverse * left.W) - (amount * right.W);
		}

		float invLength = 1.0f / result.Length();

		result.X *= invLength;
		result.Y *= invLength;
		result.Z *= invLength;
		result.W *= invLength;

		return result;
	}
    public static Quaternion Multiply(Quaternion left, Quaternion right) {
		Quaternion quaternion = new Quaternion();
		float lx = left.X;
		float ly = left.Y;
		float lz = left.Z;
		float lw = left.W;
		float rx = right.X;
		float ry = right.Y;
		float rz = right.Z;
		float rw = right.W;

		quaternion.X = (lx * rw + rx * lw) + (ly * rz) - (lz * ry);
		quaternion.Y = (ly * rw + ry * lw) + (lz * rx) - (lx * rz);
		quaternion.Z = (lz * rw + rz * lw) + (lx * ry) - (ly * rx);
		quaternion.W = (lw * rw) - (lx * rx + ly * ry + lz * rz);

		return quaternion;
	}
    public static Quaternion Multiply(Quaternion quaternion, float scale) {
		Quaternion result = new Quaternion();
		result.X = quaternion.X * scale;
		result.Y = quaternion.Y * scale;
		result.Z = quaternion.Z * scale;
		result.W = quaternion.W * scale;
		return result;
	}
    public static Quaternion Negate(Quaternion quat) {
		Quaternion result = new Quaternion();
		result.X = -quat.X;
		result.Y = -quat.Y;
		result.Z = -quat.Z;
		result.W = -quat.W;
		return result;
	}
    public static Quaternion Normalize(Quaternion quat) {
		quat.Normalize();
		return quat;
	}
    public static Quaternion RotationAxis(Vector3 axis, float angle) {
		Quaternion result = new Quaternion();

		axis = Vector3.Normalize( axis );

		float half = angle * 0.5f;
		float sin = (float)( Math.Sin( (double)( half ) ) );
		float cos = (float)( Math.Cos( (double)( half ) ) );

		result.X = axis.X * sin;
		result.Y = axis.Y * sin;
		result.Z = axis.Z * sin;
		result.W = cos;

		return result;
	}
    public static Quaternion RotationMatrix(Matrix matrix) {
		Quaternion result = new Quaternion();
		float sqrt, half; float scale = matrix.M11 + matrix.M22 + matrix.M33;

		if( scale > 0.0f )
		{
			sqrt = (float)( Math.Sqrt( (double)(scale + 1.0f) ) );

			result.W = sqrt * 0.5f;
			sqrt = 0.5f / sqrt;

			result.X = (matrix.M23 - matrix.M32) * sqrt;
			result.Y = (matrix.M31 - matrix.M13) * sqrt;
			result.Z = (matrix.M12 - matrix.M21) * sqrt;

			return result;
		}

		if( (matrix.M11 >= matrix.M22) && (matrix.M11 >= matrix.M33) )
		{
			sqrt = (float)( Math.Sqrt( (double)(1.0f + matrix.M11 - matrix.M22 - matrix.M33) ) );
			half = 0.5f / sqrt;

			result.X = 0.5f * sqrt;
			result.Y = (matrix.M12 + matrix.M21) * half;
			result.Z = (matrix.M13 + matrix.M31) * half;
			result.W = (matrix.M23 - matrix.M32) * half;

			return result;
		}

		if( matrix.M22 > matrix.M33 )
		{
			sqrt = (float)( Math.Sqrt( (double)(1.0f + matrix.M22 - matrix.M11 - matrix.M33) ) );
			half = 0.5f / sqrt;

			result.X = (matrix.M21 + matrix.M12) * half;
			result.Y = 0.5f * sqrt;
			result.Z = (matrix.M32 + matrix.M23) * half;
			result.W = (matrix.M31 - matrix.M13) * half;

			return result;
		}

		sqrt = (float)( Math.Sqrt( (double)(1.0f + matrix.M33 - matrix.M11 - matrix.M22) ) );
		half = 0.5f / sqrt;

		result.X = (matrix.M31 + matrix.M13) * half;
		result.Y = (matrix.M32 + matrix.M23) * half;
		result.Z = 0.5f * sqrt;
		result.W = (matrix.M12 - matrix.M21) * half;

		return result;
	}
    public static Quaternion RotationYawPitchRoll(float yaw, float pitch, float roll) {
		Quaternion result = new Quaternion();

		float halfRoll = roll * 0.5f;
		float sinRoll = (float)( Math.Sin( (double)( halfRoll ) ) );
		float cosRoll = (float)( Math.Cos( (double)( halfRoll ) ) );
		float halfPitch = pitch * 0.5f;
		float sinPitch = (float)( Math.Sin( (double)( halfPitch ) ) );
		float cosPitch = (float)( Math.Cos( (double)( halfPitch ) ) );
		float halfYaw = yaw * 0.5f;
		float sinYaw = (float)( Math.Sin( (double)( halfYaw ) ) );
		float cosYaw = (float)( Math.Cos( (double)( halfYaw ) ) );

		result.X = (cosYaw * sinPitch * cosRoll) + (sinYaw * cosPitch * sinRoll);
		result.Y = (sinYaw * cosPitch * cosRoll) - (cosYaw * sinPitch * sinRoll);
		result.Z = (cosYaw * cosPitch * sinRoll) - (sinYaw * sinPitch * cosRoll);
		result.W = (cosYaw * cosPitch * cosRoll) + (sinYaw * sinPitch * sinRoll);

		return result;
	}
    public static Quaternion Subtract(Quaternion left, Quaternion right) {
		Quaternion result = new Quaternion();
		result.X = left.X - right.X;
		result.Y = left.Y - right.Y;
		result.Z = left.Z - right.Z;
		result.W = left.W - right.W;
		return result;
	}
    public static Quaternion operator *(Quaternion left, Quaternion right) {
		Quaternion quaternion = new Quaternion();
		float lx = left.X;
		float ly = left.Y;
		float lz = left.Z;
		float lw = left.W;
		float rx = right.X;
		float ry = right.Y;
		float rz = right.Z;
		float rw = right.W;

		quaternion.X = (lx * rw + rx * lw) + (ly * rz) - (lz * ry);
		quaternion.Y = (ly * rw + ry * lw) + (lz * rx) - (lx * rz);
		quaternion.Z = (lz * rw + rz * lw) + (lx * ry) - (ly * rx);
		quaternion.W = (lw * rw) - (lx * rx + ly * ry + lz * rz);

		return quaternion;
	}
    public static Quaternion operator *(Quaternion quaternion, float scale) {
		Quaternion result = new Quaternion();
		result.X = quaternion.X * scale;
		result.Y = quaternion.Y * scale;
		result.Z = quaternion.Z * scale;
		result.W = quaternion.W * scale;
		return result;
	}
    public static Quaternion operator *(float scale, Quaternion quaternion) {
		Quaternion result = new Quaternion();
		result.X = quaternion.X * scale;
		result.Y = quaternion.Y * scale;
		result.Z = quaternion.Z * scale;
		result.W = quaternion.W * scale;
		return result;
	}
    public static Quaternion operator /(Quaternion lhs, float rhs) {
		Quaternion result = new Quaternion();
		result.X = lhs.X / rhs;
		result.Y = lhs.Y / rhs;
		result.Z = lhs.Z / rhs;
		result.W = lhs.W / rhs;
		return result;
	}
    public static Quaternion operator +(Quaternion lhs, Quaternion rhs) {
		Quaternion result = new Quaternion();
		result.X = lhs.X + rhs.X;
		result.Y = lhs.Y + rhs.Y;
		result.Z = lhs.Z + rhs.Z;
		result.W = lhs.W + rhs.W;
		return result;
	}
    public static Quaternion operator -(Quaternion lhs, Quaternion rhs) {
		Quaternion result = new Quaternion();
		result.X = lhs.X - rhs.X;
		result.Y = lhs.Y - rhs.Y;
		result.Z = lhs.Z - rhs.Z;
		result.W = lhs.W - rhs.W;
		return result;
	}
    public static Quaternion operator -(Quaternion quaternion) {
		Quaternion result = new Quaternion();
		result.X = -quaternion.X;
		result.Y = -quaternion.Y;
		result.Z = -quaternion.Z;
		result.W = -quaternion.W;
		return result;
	}
    public static bool operator ==(Quaternion left, Quaternion right) {
		return Quaternion.Equals( left, right );
	}
    public static bool operator !=(Quaternion left, Quaternion right) {
		return !Quaternion.Equals( left, right );
	}
    public override string ToString() {
		return String.Format( CultureInfo.InvariantCulture, "X:{0} Y:{1} Z:{2} W:{2}", Helper.FloatToString(X), Helper.FloatToString(Y), Helper.FloatToString(Z), Helper.FloatToString(W) );
	}
    public override int GetHashCode() {
		return X.GetHashCode() + Y.GetHashCode() + Z.GetHashCode() + W.GetHashCode();
	}
    public override bool Equals(object value) {
		if( value == null )
			return false;

		if( value.GetType() != GetType() )
			return false;

		return Equals( (Quaternion)( value ) );
	}
    public bool Equals(Quaternion value) {
		return ( X == value.X && Y == value.Y && Z == value.Z && W == value.W );
	}
    public static bool Equals(ref Quaternion value1, ref Quaternion value2) {
		return ( value1.X == value2.X && value1.Y == value2.Y && value1.Z == value2.Z && value1.W == value2.W );
	}
    public static Quaternion FromRotation(Vector3 Rotation) { 
		
		
		
		
		
		
		
		

		
		
		
		

		
		

		
		
		

		
		
		

		float rotX = Helper.DegreeToRadian(Rotation.X);
		float rotY = Helper.DegreeToRadian(Rotation.Y);
		float rotZ = Helper.DegreeToRadian(Rotation.Z);

		Quaternion qyaw  = Quaternion.RotationAxis(Vector3.WorldUp, rotZ);
		qyaw.Normalize();
		Quaternion qpitch = Quaternion.RotationAxis(Vector3.WorldEast, rotX);
		qpitch.Normalize();
		Quaternion qroll = Quaternion.RotationAxis(Vector3.WorldNorth, rotY);
		qroll.Normalize();
		Quaternion yawpitch = qyaw * qpitch * qroll; 
		yawpitch.Normalize();
		return yawpitch;
	}
    public Vector3 ToRotation() { 
		
		
		
		float pitch = (float)System.Math.Atan2(2.0f * (Y*Z + W*X), W*W - X*X - Y*Y + Z*Z);
		float yaw =   (float)System.Math.Atan2(2.0f * (X*Y + W*Z), W*W + X*X - Y*Y - Z*Z);
		float roll =  (float)System.Math.Asin(-2.0f * (X*Z - W*Y));
		return new Vector3(Helper.RadianToDegree(pitch), Helper.RadianToDegree(roll), Helper.RadianToDegree(yaw));
	}
    public string ToString(string Seperator, int Digits) {
		return String.Format( CultureInfo.InvariantCulture, "{0}{4}{1}{4}{2}{4}{3}", Helper.FloatToString(X,Digits), Helper.FloatToString(Y,Digits), Helper.FloatToString(Z,Digits), Helper.FloatToString(W,Digits), Seperator );
	}
  }
}
namespace GTA {
  public partial struct ColorIndex {
    private int pIndex;
    internal static int[] colary;
    internal static string[] colnamary;
    internal static string GetNameOf(int Index) {
		if ((Index<0) || (Index>=colnamary.Length)) return "Unknown";
		return colnamary[Index];
	}
    internal static ColorIndex FromKnownName(string Name) {
		for (int i = 0; i<colnamary.Length; i++) {
			if (Name.Equals(colnamary[i], StringComparison.InvariantCultureIgnoreCase))
				return new ColorIndex(i);
		}
		return new ColorIndex(0);
	}
    public ColorIndex(int ColorIndex) {
		
		this.pIndex = ColorIndex;
	}
    public int Index { get {
		return pIndex;
	} }
    public string Name { get {
		return GetNameOf(pIndex);
	} }
    public int R { get {
		return ToColor().R;
	} }
    public int G { get {
		return ToColor().G;
	} }
    public int B { get {
		return ToColor().B;
	} }
    public int ToARGB() {
		if ((pIndex<0) || (pIndex>133)) return 0;
		return unchecked((int)((uint)colary[pIndex] | 0xFF000000));
	}
    public System.Drawing.Color ToColor() {
		return System.Drawing.Color.FromArgb(ToARGB());
	}
    public static implicit operator ColorIndex(int source) {
		return new ColorIndex(source);
	}
    public static implicit operator System.Drawing.Color(ColorIndex source) {
		return source.ToColor();
	}
    public static ColorIndex Black { get { return new ColorIndex(0); } }
    public static ColorIndex BlackPoly { get { return new ColorIndex(1); } }
    public static ColorIndex ConcordBluePoly { get { return new ColorIndex(2); } }
    public static ColorIndex PewterGrayPoly { get { return new ColorIndex(3); } }
    public static ColorIndex SilverStonePoly { get { return new ColorIndex(4); } }
    public static ColorIndex WinningSilverPoly { get { return new ColorIndex(5); } }
    public static ColorIndex SteelGrayPoly { get { return new ColorIndex(6); } }
    public static ColorIndex ShadowSilverPoly { get { return new ColorIndex(7); } }
    public static ColorIndex SilverStonePoly2 { get { return new ColorIndex(8); } }
    public static ColorIndex PorcelainSilverPoly { get { return new ColorIndex(9); } }
    public static ColorIndex GrayPoly { get { return new ColorIndex(10); } }
    public static ColorIndex AnthraciteGrayPoly { get { return new ColorIndex(11); } }
    public static ColorIndex AstraSilverPoly { get { return new ColorIndex(12); } }
    public static ColorIndex AscotGray { get { return new ColorIndex(13); } }
    public static ColorIndex ClearCrystalBlueFrostPoly { get { return new ColorIndex(14); } }
    public static ColorIndex SilverPoly { get { return new ColorIndex(15); } }
    public static ColorIndex DarkTitaniumPoly { get { return new ColorIndex(16); } }
    public static ColorIndex TitaniumFrostPoly { get { return new ColorIndex(17); } }
    public static ColorIndex PoliceWhite { get { return new ColorIndex(18); } }
    public static ColorIndex MediumGrayPoly { get { return new ColorIndex(19); } }
    public static ColorIndex MediumGrayPoly2 { get { return new ColorIndex(20); } }
    public static ColorIndex SteelGrayPoly2 { get { return new ColorIndex(21); } }
    public static ColorIndex SlateGray { get { return new ColorIndex(22); } }
    public static ColorIndex GunMetalPoly { get { return new ColorIndex(23); } }
    public static ColorIndex LightBlueGrey { get { return new ColorIndex(24); } }
    public static ColorIndex SecuricorLightGray { get { return new ColorIndex(25); } }
    public static ColorIndex ArcticWhite { get { return new ColorIndex(26); } }
    public static ColorIndex VeryRed { get { return new ColorIndex(27); } }
    public static ColorIndex TorinoRedPearl { get { return new ColorIndex(28); } }
    public static ColorIndex FormulaRed { get { return new ColorIndex(29); } }
    public static ColorIndex BlazeRed { get { return new ColorIndex(30); } }
    public static ColorIndex GracefulRedMica { get { return new ColorIndex(31); } }
    public static ColorIndex GarnetRedPoly { get { return new ColorIndex(32); } }
    public static ColorIndex DesertRed { get { return new ColorIndex(33); } }
    public static ColorIndex CabernetRedPoly { get { return new ColorIndex(34); } }
    public static ColorIndex TurismoRed { get { return new ColorIndex(35); } }
    public static ColorIndex DesertRed2 { get { return new ColorIndex(36); } }
    public static ColorIndex CurrantRedSolid { get { return new ColorIndex(37); } }
    public static ColorIndex CurrantRedPoly { get { return new ColorIndex(38); } }
    public static ColorIndex ElectricCurrantRedPoly { get { return new ColorIndex(39); } }
    public static ColorIndex MediumCabernetSolid { get { return new ColorIndex(40); } }
    public static ColorIndex WildStrawberryPoly { get { return new ColorIndex(41); } }
    public static ColorIndex MediumRedSolid { get { return new ColorIndex(42); } }
    public static ColorIndex BrightRed { get { return new ColorIndex(43); } }
    public static ColorIndex BrightRed2 { get { return new ColorIndex(44); } }
    public static ColorIndex MediumGarnetRedPoly { get { return new ColorIndex(45); } }
    public static ColorIndex BrilliantRedPoly { get { return new ColorIndex(46); } }
    public static ColorIndex BrilliantRedPoly2 { get { return new ColorIndex(47); } }
    public static ColorIndex AlabasterSolid { get { return new ColorIndex(48); } }
    public static ColorIndex TwilightBluePoly { get { return new ColorIndex(49); } }
    public static ColorIndex TorchRed { get { return new ColorIndex(50); } }
    public static ColorIndex Green { get { return new ColorIndex(51); } }
    public static ColorIndex DeepJewelGreen { get { return new ColorIndex(52); } }
    public static ColorIndex AgateGreen { get { return new ColorIndex(53); } }
    public static ColorIndex PetrolBlueGreenPoly { get { return new ColorIndex(54); } }
    public static ColorIndex Hoods { get { return new ColorIndex(55); } }
    public static ColorIndex Green2 { get { return new ColorIndex(56); } }
    public static ColorIndex DarkGreenPoly { get { return new ColorIndex(57); } }
    public static ColorIndex RioRed { get { return new ColorIndex(58); } }
    public static ColorIndex SecuricorDarkGreen { get { return new ColorIndex(59); } }
    public static ColorIndex SeafoamPoly { get { return new ColorIndex(60); } }
    public static ColorIndex PastelAlabasterSolid { get { return new ColorIndex(61); } }
    public static ColorIndex MidnightBlue { get { return new ColorIndex(62); } }
    public static ColorIndex StrikingBlue { get { return new ColorIndex(63); } }
    public static ColorIndex SaxonyBluePoly { get { return new ColorIndex(64); } }
    public static ColorIndex JasperGreenPoly { get { return new ColorIndex(65); } }
    public static ColorIndex MarinerBlue { get { return new ColorIndex(66); } }
    public static ColorIndex HarborBluePoly { get { return new ColorIndex(67); } }
    public static ColorIndex DiamondBluePoly { get { return new ColorIndex(68); } }
    public static ColorIndex SurfBlue { get { return new ColorIndex(69); } }
    public static ColorIndex NauticalBluePoly { get { return new ColorIndex(70); } }
    public static ColorIndex LightCrystalBluePoly { get { return new ColorIndex(71); } }
    public static ColorIndex MedRegattaBluePoly { get { return new ColorIndex(72); } }
    public static ColorIndex SpinnakerBlueSolid { get { return new ColorIndex(73); } }
    public static ColorIndex UltraBluePoly { get { return new ColorIndex(74); } }
    public static ColorIndex BrightBluePoly { get { return new ColorIndex(75); } }
    public static ColorIndex NassauBluePoly { get { return new ColorIndex(76); } }
    public static ColorIndex MediumSapphireBluePoly { get { return new ColorIndex(77); } }
    public static ColorIndex SteelBluePoly { get { return new ColorIndex(78); } }
    public static ColorIndex LightSapphireBluePoly { get { return new ColorIndex(79); } }
    public static ColorIndex MalachitePoly { get { return new ColorIndex(80); } }
    public static ColorIndex MediumMauiBluePoly { get { return new ColorIndex(81); } }
    public static ColorIndex BrightBluePoly2 { get { return new ColorIndex(82); } }
    public static ColorIndex BrightBluePoly3 { get { return new ColorIndex(83); } }
    public static ColorIndex Blue { get { return new ColorIndex(84); } }
    public static ColorIndex DarkSapphireBluePoly { get { return new ColorIndex(85); } }
    public static ColorIndex LightSapphireBluePoly2 { get { return new ColorIndex(86); } }
    public static ColorIndex MediumSapphireBlueFiremist { get { return new ColorIndex(87); } }
    public static ColorIndex TwilightBluePoly2 { get { return new ColorIndex(88); } }
    public static ColorIndex TaxiYellow { get { return new ColorIndex(89); } }
    public static ColorIndex RaceYellowSolid { get { return new ColorIndex(90); } }
    public static ColorIndex PastelAlabaster { get { return new ColorIndex(91); } }
    public static ColorIndex OxfordWhiteSolid { get { return new ColorIndex(92); } }
    public static ColorIndex Flax { get { return new ColorIndex(93); } }
    public static ColorIndex MediumFlax { get { return new ColorIndex(94); } }
    public static ColorIndex PuebloBeige { get { return new ColorIndex(95); } }
    public static ColorIndex LightIvory { get { return new ColorIndex(96); } }
    public static ColorIndex SmokeSilverPoly { get { return new ColorIndex(97); } }
    public static ColorIndex BisqueFrostPoly { get { return new ColorIndex(98); } }
    public static ColorIndex ClassicRed { get { return new ColorIndex(99); } }
    public static ColorIndex VermilionSolid { get { return new ColorIndex(100); } }
    public static ColorIndex VermillionSolid { get { return new ColorIndex(101); } }
    public static ColorIndex BistonBrownPoly { get { return new ColorIndex(102); } }
    public static ColorIndex LightBeechwoodPoly { get { return new ColorIndex(103); } }
    public static ColorIndex DarkBeechwoodPoly { get { return new ColorIndex(104); } }
    public static ColorIndex DarkSablePoly { get { return new ColorIndex(105); } }
    public static ColorIndex MediumBeechwoodPoly { get { return new ColorIndex(106); } }
    public static ColorIndex WoodrosePoly { get { return new ColorIndex(107); } }
    public static ColorIndex SandalwoodFrostPoly { get { return new ColorIndex(108); } }
    public static ColorIndex MediumSandalwoodPoly { get { return new ColorIndex(109); } }
    public static ColorIndex CopperBeige { get { return new ColorIndex(110); } }
    public static ColorIndex WarmGreyMica { get { return new ColorIndex(111); } }
    public static ColorIndex White { get { return new ColorIndex(112); } }
    public static ColorIndex FrostWhite { get { return new ColorIndex(113); } }
    public static ColorIndex HoneyBeigePoly { get { return new ColorIndex(114); } }
    public static ColorIndex SeafoamPoly2 { get { return new ColorIndex(115); } }
    public static ColorIndex LightTitaniumPoly { get { return new ColorIndex(116); } }
    public static ColorIndex LightChampagnePoly { get { return new ColorIndex(117); } }
    public static ColorIndex ArcticPearl { get { return new ColorIndex(118); } }
    public static ColorIndex LightDriftwoodPoly { get { return new ColorIndex(119); } }
    public static ColorIndex WhiteDiamondPearl { get { return new ColorIndex(120); } }
    public static ColorIndex AntelopeBeige { get { return new ColorIndex(121); } }
    public static ColorIndex CurrantBluePoly { get { return new ColorIndex(122); } }
    public static ColorIndex CrystalBluePoly { get { return new ColorIndex(123); } }
    public static ColorIndex TempleCurtainPurple { get { return new ColorIndex(124); } }
    public static ColorIndex CherryRed { get { return new ColorIndex(125); } }
    public static ColorIndex SecuricorDarkGreen2 { get { return new ColorIndex(126); } }
    public static ColorIndex TaxiYellow2 { get { return new ColorIndex(127); } }
    public static ColorIndex PoliceCarBlue { get { return new ColorIndex(128); } }
    public static ColorIndex MellowBurgundy { get { return new ColorIndex(129); } }
    public static ColorIndex DesertTaupePoly { get { return new ColorIndex(130); } }
    public static ColorIndex LammyOrange { get { return new ColorIndex(131); } }
    public static ColorIndex LammyYellow { get { return new ColorIndex(132); } }
    public static ColorIndex VeryWhite { get { return new ColorIndex(133); } }
    public override string ToString() {
		return Name;
	}
  }
}
namespace GTA.value {
  public abstract partial class Tasks {
    protected Ped ped;
    protected static int MAX_DURATION = 3600000;
    internal Tasks(Ped ped) {
		this.ped = ped;
	}
    public void AimAt(Vector3 target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskAimGunAtCoord(ped.Handle, target.X, target.Y, target.Z, duration);
	}
    public void AimAt(Ped target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskAimGunAtChar(ped.Handle, target.Handle, duration);
	}
    public void CruiseWithVehicle(GTA.Vehicle Vehicle, float SpeedMph, bool ObeyTrafficLaws) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((Vehicle.Handle != 0) && (!Vehicle.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskCarDriveWander(ped.Handle, Vehicle.Handle, SpeedMph, (ObeyTrafficLaws ? 1 : 2));
	}
    public void Die() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskDie(ped.Handle);
	}
    public void DrivePointRoute(GTA.Vehicle Vehicle, float Speed, params Vector3[] RoutePoints) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((Vehicle.Handle != 0) && (!Vehicle.Exists())) { throw new NonExistingObjectException(); };
		if (((object)(RoutePoints) == null) || (RoutePoints.Length == 0)) return;
		Scripting.TaskFlushRoute();
		for (int i = 0; i < RoutePoints.Length; i++) {
			Scripting.TaskExtendRoute(RoutePoints[i].X, RoutePoints[i].Y, RoutePoints[i].Z);
		}
		Scripting.TaskDrivePointRoute(ped.Handle, Vehicle.Handle, Speed);
	}
    public void DriveTo(Ped TargetPed, float SpeedMph, bool ObeyTrafficLaws, bool AllowToDriveRoadsWrongWay) {
		DriveTo(Vehicle.AnyVehicle, TargetPed, SpeedMph, ObeyTrafficLaws, AllowToDriveRoadsWrongWay);
	}
    public void DriveTo(Ped TargetPed, float SpeedMph, bool ObeyTrafficLaws) {
		DriveTo(Vehicle.AnyVehicle, TargetPed, SpeedMph, ObeyTrafficLaws);
	}
    public void DriveTo(GTA.Vehicle TargetVehicle, float SpeedMph, bool ObeyTrafficLaws, bool AllowToDriveRoadsWrongWay) {
		DriveTo(Vehicle.AnyVehicle, TargetVehicle, SpeedMph, ObeyTrafficLaws, AllowToDriveRoadsWrongWay);
	}
    public void DriveTo(GTA.Vehicle TargetVehicle, float SpeedMph, bool ObeyTrafficLaws) {
		DriveTo(Vehicle.AnyVehicle, TargetVehicle, SpeedMph, ObeyTrafficLaws);
	}
    public void DriveTo(Vector3 Target, float SpeedMph, bool ObeyTrafficLaws, bool AllowToDriveRoadsWrongWay) {
		DriveTo(Vehicle.AnyVehicle, Target, SpeedMph, ObeyTrafficLaws, AllowToDriveRoadsWrongWay);
	}
    public void DriveTo(Vector3 Target, float SpeedMph, bool ObeyTrafficLaws) {
		DriveTo(Vehicle.AnyVehicle, Target, SpeedMph, ObeyTrafficLaws);
	}
    public void DriveTo(GTA.Vehicle Vehicle, Ped TargetPed, float SpeedMph, bool ObeyTrafficLaws, bool AllowToDriveRoadsWrongWay) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((Vehicle.Handle != 0) && (!Vehicle.Exists())) { throw new NonExistingObjectException(); };
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		if (!AllowToDriveRoadsWrongWay)
			Scripting.TaskCarMissionPedTargetNotAgainstTraffic(ped.Handle, Vehicle.Handle, TargetPed.Handle, 4, SpeedMph, (ObeyTrafficLaws ? 1 : 2), 5, 10);
		else
			Scripting.TaskCarMissionPedTarget(ped.Handle, Vehicle.Handle, TargetPed.Handle, 4, SpeedMph, (ObeyTrafficLaws ? 1 : 2), 5, 10);
	}
    public void DriveTo(GTA.Vehicle Vehicle, Ped TargetPed, float SpeedMph, bool ObeyTrafficLaws) {
		DriveTo(Vehicle, TargetPed, SpeedMph, ObeyTrafficLaws, true);
	}
    public void DriveTo(GTA.Vehicle Vehicle, GTA.Vehicle TargetVehicle, float SpeedMph, bool ObeyTrafficLaws, bool AllowToDriveRoadsWrongWay) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((Vehicle.Handle != 0) && (!Vehicle.Exists())) { throw new NonExistingObjectException(); };
		if (!TargetVehicle.Exists()) { throw new NonExistingObjectException(); };
		if (!AllowToDriveRoadsWrongWay)
			Scripting.TaskCarMissionNotAgainstTraffic(ped.Handle, Vehicle.Handle, TargetVehicle.Handle, 1, SpeedMph, (ObeyTrafficLaws ? 1 : 2), 10, 5);
		else
			Scripting.TaskCarMission(ped.Handle, Vehicle.Handle, TargetVehicle.Handle, 1, SpeedMph, (ObeyTrafficLaws ? 1 : 2), 10, 5);
	}
    public void DriveTo(GTA.Vehicle Vehicle, GTA.Vehicle TargetVehicle, float SpeedMph, bool ObeyTrafficLaws) {
		DriveTo(Vehicle, TargetVehicle, SpeedMph, ObeyTrafficLaws, true);
	}
    public void DriveTo(GTA.Vehicle Vehicle, Vector3 Target, float SpeedMph, bool ObeyTrafficLaws, bool AllowToDriveRoadsWrongWay) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((Vehicle.Handle != 0) && (!Vehicle.Exists())) { throw new NonExistingObjectException(); };
		if (!AllowToDriveRoadsWrongWay)
			Scripting.TaskCarMissionCoorsTargetNotAgainstTraffic(ped.Handle, Vehicle.Handle, Target.X, Target.Y, Target.Z, 4, SpeedMph, (ObeyTrafficLaws ? 1 : 2), 5, 10);
		else
			Scripting.TaskCarMissionCoorsTarget(ped.Handle, Vehicle.Handle, Target.X, Target.Y, Target.Z, 4, SpeedMph, (ObeyTrafficLaws ? 1 : 2), 5, 10);
	}
    public void DriveTo(GTA.Vehicle Vehicle, Vector3 Target, float SpeedMph, bool ObeyTrafficLaws) {
		DriveTo(Vehicle, Target, SpeedMph, ObeyTrafficLaws, false);
	}
    public void EnterVehicle() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskEnterCarAsPassenger(ped.Handle, 0, 0, -2);
	}
    public void EnterVehicle(GTA.Vehicle vehicle, GTA.VehicleSeat Seat) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((vehicle.Handle != 0) && (!vehicle.Exists())) { throw new NonExistingObjectException(); };
		if (Seat <= VehicleSeat.None) return;
		if (Seat == VehicleSeat.Driver)
			Scripting.TaskEnterCarAsDriver(ped.Handle, vehicle.Handle, 0);
		else
			Scripting.TaskEnterCarAsPassenger(ped.Handle, vehicle.Handle, 0, (int)Seat);
	}
    public void FightAgainst(Ped target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskCombatTimed(ped.Handle, target.Handle, duration);
	}
    public void FightAgainst(Ped target) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskCombat(ped.Handle, target.Handle);
	}
    public void FightAgainstHatedTargets(float radius, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskCombatHatedTargetsAroundCharTimed(ped.Handle, radius, duration);
	}
    public void FightAgainstHatedTargets(float radius) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskCombatHatedTargetsAroundChar(ped.Handle, radius);
	}
    public void FleeFromChar(Ped target, bool onPavements, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		if (onPavements)
			Scripting.TaskSmartFleeCharPreferringPavements(ped.Handle, target.Handle, 100.0f, duration);
		else
			Scripting.TaskSmartFleeChar(ped.Handle, target.Handle, 100.0f, duration);
	}
    public void FleeFromChar(Ped target, bool onPavements) {
		FleeFromChar(target, onPavements, -1);
	}
    public void FleeFromChar(Ped target) {
		FleeFromChar(target, false, -1);
	}
    public void GoTo(Ped TargetPed, float OffsetRight, float OffsetFront, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskGotoCharOffset(ped.Handle, TargetPed.Handle, duration, OffsetRight, OffsetFront);
	}
    public void GoTo(Ped TargetPed, float OffsetRight, float OffsetFront) {
		GoTo(TargetPed, OffsetRight, OffsetFront, -1);
	}
    public void GoTo(Ped TargetPed) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskGotoCharOffset(ped.Handle, TargetPed.Handle, -1, 0.0f, 0.0f);
	}
    public void GoTo(Vector3 Position, bool IgnorePaths) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (IgnorePaths)
			Scripting.TaskGoStraightToCoord(ped.Handle, Position.X, Position.Y, Position.Z, 2, -1);
		else
			Scripting.TaskFollowNavMeshToCoord(ped.Handle,Position.X, Position.Y, Position.Z, 2, -1, 1.0f);
	}
    public void GoTo(Vector3 Position) {
		GoTo(Position, false);
	}
    public void GuardCurrentPosition() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskGuardCurrentPosition(ped.Handle, 15.0f, 10.0f, 1);
	}
    public void HandsUp(int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (duration<0) duration=MAX_DURATION;
		Scripting.TaskHandsUp(ped.Handle, duration);
	}
    public void LandHelicopter(Vehicle heli, Vector3 Position) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((heli.Handle != 0) && (!heli.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskHeliMission(ped.Handle, heli.Handle, 0, 0, Position.X, Position.Y, Position.Z, 5, 0.0f, 0, -1.0f, -1, -1);
	}
    public void LeaveVehicle(Vehicle vehicle, bool CloseDoor) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((vehicle.Handle != 0) && (!vehicle.Exists())) { throw new NonExistingObjectException(); };
		if (CloseDoor)
			Scripting.TaskLeaveCar(ped.Handle,vehicle.Handle);
		else
			Scripting.TaskLeaveCarDontCloseDoor(ped.Handle,vehicle.Handle);
	}
    public void LeaveVehicle() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskLeaveAnyCar(ped.Handle);
	}
    public void LeaveVehicleImmediately(Vehicle vehicle) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if ((vehicle.Handle != 0) && (!vehicle.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskLeaveCarImmediately(ped.Handle,vehicle.Handle);
	}
    public void LookAt(GTA.Vector3 target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskLookAtCoord(ped.Handle, target.X, target.Y, target.Z, duration, 0);
	}
    public void LookAt(GTA.Object target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskLookAtObject(ped.Handle, target.Handle, duration, 0);
	}
    public void LookAt(GTA.Vehicle target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskLookAtVehicle(ped.Handle, target.Handle, duration, 0);
	}
    public void LookAt(GTA.Ped target, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskLookAtChar(ped.Handle, target.Handle, duration, 0);
	}
    public void PlayAnimation(GTA.AnimationSet AnimationSet, string AnimationName, float Speed, AnimationFlags Flags) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (object.ReferenceEquals(AnimationSet,null)) return;
		if (!AnimationSet.LoadToMemoryNow()) return;
		string pAnimName = (AnimationName);
		string pAnimSet = (AnimationSet.Name);
		try {
			Scripting.TaskPlayAnimWithFlags(ped.Handle, pAnimName, pAnimSet, Speed, -1, (int)Flags);
		} finally {
			
			
		}
	}
    public void PlayAnimation(GTA.AnimationSet AnimationSet, string AnimationName, float Speed) {
		PlayAnimation(AnimationSet, AnimationName, Speed, AnimationFlags.None);
	}
    public void PutAwayMobilePhone() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskUseMobilePhone(ped.Handle, false);
	}
    public void RunTo(Vector3 Position, bool IgnorePaths) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (IgnorePaths)
			Scripting.TaskGoStraightToCoord(ped.Handle, Position.X, Position.Y, Position.Z, 4, -1);
		else
			Scripting.TaskFollowNavMeshToCoord(ped.Handle,Position.X, Position.Y, Position.Z, 4, -1, 1.0f);
	}
    public void RunTo(Vector3 Position) {
		RunTo(Position, false);
	}
    public void ShootAt(Ped target, ShootMode mode, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskShootAtChar(ped.Handle, target.Handle, duration, (int)mode);
	}
    public void ShootAt(Ped target, ShootMode mode) {
		ShootAt(target, mode, -1);
	}
    public void StandStill(int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (duration<0) duration=MAX_DURATION;
		Scripting.TaskStandStill(ped.Handle,duration);
	}
    public void SwapWeapon(GTA.Weapon Weapon) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskSwapWeapon(ped.Handle,(int)Weapon);
	}
    public void StartScenario(string ScenarioName, Vector3 Position) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		string ptr = (ScenarioName);
		Scripting.TaskStartScenarioAtPosition(ped.Handle, ptr, Position.X, Position.Y, Position.Z, 0);
		
	}
    public void TurnTo(Vector3 Position) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskTurnCharToFaceCoord(ped.Handle, Position.X, Position.Y, Position.Z);
	}
    public void TurnTo(Ped target) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TaskTurnCharToFaceChar(ped.Handle, target.Handle);
	}
    public void UseMobilePhone() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskUseMobilePhone(ped.Handle, true);
	}
    public void UseMobilePhone(int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskUseMobilePhoneTimed(ped.Handle, duration);
	}
    public void Wait(int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (duration<0) duration=MAX_DURATION;
		Scripting.TaskPause(ped.Handle,duration);
	}
    public void WanderAround() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.TaskWanderStandard(ped.Handle);
	}
    public void WarpIntoVehicle(GTA.Vehicle vehicle, GTA.VehicleSeat Seat) {
		if (Seat <= VehicleSeat.None) return;
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		if (Seat == VehicleSeat.Driver)
			Scripting.TaskWarpCharIntoCarAsDriver(ped.Handle, vehicle.Handle);
		else
			Scripting.TaskWarpCharIntoCarAsPassenger(ped.Handle, vehicle.Handle, (int)Seat);
	}
    internal void WalkRelativeToPed(Ped target, float OffsetToRight, float OffsetToFront, int duration) {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		if (!target.Exists()) { throw new NonExistingObjectException(); };
		if (duration<0) duration=-1;
		Scripting.TaskGotoCharOffset(ped.Handle, target.Handle, duration, OffsetToRight, OffsetToFront);
	}
  }
  public partial class PedTasks : Tasks {
    internal PedTasks(Ped ped) : base(ped) {
	}
    public bool AlwaysKeepTask { set {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.SetCharKeepTask(ped.Handle,value);
	} }
    public void ClearAll() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.ClearCharTasks(ped.Handle);
	}
    public void ClearAllImmediately() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.ClearCharTasksImmediately(ped.Handle);
	}
    public void ClearSecondary() {
		if ((ped.Handle != 0) && (!ped.Exists())) { throw new NonExistingObjectException(); };
		Scripting.ClearCharSecondaryTask(ped.Handle);
	}
    public void PerformSequence(TaskSequence sequence) {
		if (sequence == null) return;
		sequence.Perform(ped);
	}
  }
}
namespace GTA {
  public partial class TaskSequence {
    private int pHandle;
    private bool bClosed;
    private void CreatePedNull() {
		if (hasPedNull) return;
		hasPedNull = true;
		
		pednull = new GTA.Ped(0);
		
	}
    private static bool hasPedNull;
    private static GTA.Ped pednull;
    internal TaskSequence(int Handle) {
		this.pHandle = Handle;
		CreatePedNull();
	}
    public TaskSequence() {
		int task = 0;
		Scripting.OpenSequenceTask(out task);
		this.pHandle = task;
		CreatePedNull();
	}
    public int Handle { get {
		return pHandle;
	} }
    public value.Tasks AddTask { get {
		if (bClosed) {
			throw new Exception("You can't add Tasks to a closed TaskSequence!");
			return null;
		}
		return pednull.Task;
	} }
    public void Perform(GTA.Ped TargetPed) {
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		if (!bClosed) {
			bClosed = true;
			Scripting.CloseSequenceTask(pHandle);
		}
		Scripting.ClearCharTasks(TargetPed.Handle);
		
		TargetPed.BlockPermanentEvents = true;
		Scripting.TaskPerformSequence(TargetPed.Handle, pHandle);
	}
  }
}
namespace GTA {
  public enum DecisionCategory {
		Behavior,
		Combat,
		GroupBehavior,
		GroupCombat,
	}
  public partial class DecisionMaker : GTA.@base.HandleObject {
    internal const int COPY_OFFSET = 0xFFFF + 1;
    public enum BehaviorTemplate {
			None = 0,
			Normal = 1,
			Tough = 2,
			Weak = 3,
		}
    public enum CombatTemplate {
			GP_CR = 0,
			GP_NO = 1,
			GP_PR = 2,
			GP_Hide = 3,
			M_NO_NO = 4,
			M_Coward = 5,
			
			
			CopNormal = 8,
			CopWantedLevel1 = 9,
			CopWantedLevel2 = 10,
			CopWantedLevel3 = 11,
		}
    public enum CopyTemplate {
			Behavior_CR_Norm	= COPY_OFFSET + 0,
			Behavior_m_norm	= COPY_OFFSET + 1,
			Behavior_m_plyr	= COPY_OFFSET + 2,
			Behavior_GP_Norm	= COPY_OFFSET + 3,
			Behavior_GP_JustFollow		= COPY_OFFSET + 4,
			Behavior_Cop		= COPY_OFFSET + 5,
			Behavior_R_Norm	= COPY_OFFSET + 6,
			Behavior_Fireman	= COPY_OFFSET + 7,
			Behavior_m_empty	= COPY_OFFSET + 8,
			Combat_gp_cr		= COPY_OFFSET + 9,
			Combat_gp_no		= COPY_OFFSET + 10,
			Combat_gp_pr		= COPY_OFFSET + 11,
			Combat_gp_hide		= COPY_OFFSET + 12,
			Combat_m_no_no		= COPY_OFFSET + 13,
			Combat_m_Coward	= COPY_OFFSET + 14,
			
			
			Combat_cop_nrm		= COPY_OFFSET + 17,
			Combat_cop_wl1		= COPY_OFFSET + 18,
			Combat_cop_wl2		= COPY_OFFSET + 19,
			Combat_cop_wl3		= COPY_OFFSET + 20,
			
			
			Behavior_m_tough	= COPY_OFFSET + 23,
			Behavior_m_weak	= COPY_OFFSET + 24,
			Combat_m_Empty		= COPY_OFFSET + 25,
			
			Combat_m_no_de		= COPY_OFFSET + 27,
			Combat_m_no_fi		= COPY_OFFSET + 28,
			Combat_m_hide		= COPY_OFFSET + 29,
			Combat_m_cr_de		= COPY_OFFSET + 30,
			Combat_m_cr_no		= COPY_OFFSET + 31,
			Combat_m_cr_fi		= COPY_OFFSET + 32,
			Combat_m_pr_de		= COPY_OFFSET + 33,
			Combat_m_pr_no		= COPY_OFFSET + 34,
			Combat_m_pr_fi		= COPY_OFFSET + 35,
			Combat_m_boss		= COPY_OFFSET + 36,
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
			
		}
    private DecisionCategory pCategory;
    internal DecisionMaker(int Handle, DecisionCategory Category) : base(Handle) {
		pCategory = Category;
	}
    internal override bool InternalCheckExists() {
		return Scripting.DoesDecisionMakerExist(pHandle);
	}
    public static DecisionMaker LoadBehavior(BehaviorTemplate Template) {
		int dm = 0;
		Scripting.LoadCharDecisionMaker((int)Template, out dm);
		if (dm == 0) return null;
		return new DecisionMaker(dm, DecisionCategory.Behavior);
	}
    public static DecisionMaker LoadCombat(CombatTemplate Template) {
		int dm = 0;
		Scripting.LoadCombatDecisionMaker((int)Template, out dm);
		if (dm == 0) return null;
		return new DecisionMaker(dm, DecisionCategory.Combat);
	}
    public static DecisionMaker CopyBehavior(CopyTemplate Template) {
		int dm = 0;
		Scripting.CopyCharDecisionMaker((int)Template, out dm);
		if (dm == 0) return null;
		return new DecisionMaker(dm, DecisionCategory.Behavior);
	}
    public static DecisionMaker CopyCombat(CopyTemplate Template) {
		int dm = 0;
		Scripting.CopyCombatDecisionMaker((int)Template, out dm);
		if (dm == 0) return null;
		return new DecisionMaker(dm, DecisionCategory.Combat);
	}
    public static DecisionMaker CopyBehaviorForGroupMembers(CopyTemplate Template) {
		int dm = 0;
		Scripting.CopyGroupCharDecisionMaker((int)Template, out dm);
		if (dm == 0) return null;
		return new DecisionMaker(dm, DecisionCategory.GroupBehavior);
	}
    public static DecisionMaker CopyCombatForGroupMembers(CopyTemplate Template) {
		int dm = 0;
		Scripting.CopyGroupCombatDecisionMaker((int)Template, out dm);
		if (dm == 0) return null;
		return new DecisionMaker(dm, DecisionCategory.GroupCombat);
	}
    public DecisionCategory Category { get {
		return pCategory;
	} }
    public void ApplyTo(GTA.Ped ped) {
		if ((object)(ped) == null) return;
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		switch (pCategory) {
			case DecisionCategory.Behavior:
				Scripting.SetCharDecisionMaker(ped.Handle,pHandle);
				return;
			case DecisionCategory.Combat:
				Scripting.SetCombatDecisionMaker(ped.Handle,pHandle);
				return;
			case DecisionCategory.GroupBehavior:
				Scripting.SetGroupCharDecisionMaker(ped.Handle,pHandle);
				return;
			case DecisionCategory.GroupCombat:
				Scripting.SetGroupCombatDecisionMaker(ped.Handle,pHandle);
				return;
		}
	}
    public void RemoveEventResponse(int EventID) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		switch (pCategory) {
			case DecisionCategory.Behavior:
			case DecisionCategory.GroupBehavior:
				Scripting.ClearCharDecisionMakerEventResponse(pHandle,EventID);
				return;
			case DecisionCategory.Combat:
			case DecisionCategory.GroupCombat:
				Scripting.ClearCombatDecisionMakerEventResponse(pHandle,EventID);
				return;
			
			
			
		}
	}
    public void AddEventResponse(int EventID, int ResponseID, float param1, float param2, float param3, float param4) {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		switch (pCategory) {
			case DecisionCategory.Behavior:
			case DecisionCategory.GroupBehavior:
				Scripting.AddCharDecisionMakerEventResponse(pHandle,EventID,ResponseID,param1,param2,param3,param4,1,1);
				return;
			case DecisionCategory.Combat:
			case DecisionCategory.GroupCombat:
				Scripting.AddCombatDecisionMakerEventResponse(pHandle,EventID,ResponseID,param1,param2,param3,param4,1,1);
				return;
			
			
			
		}
	}
    public bool CanChangeTarget { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeCanChangeTarget(pHandle,value);
	} }
    public int Caution { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeCaution(pHandle,value);
	} }
    public int FireRate { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeFireRate(pHandle,value);
	} }
    public int LowHealth { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeLowHealth(pHandle,value);
	} }
    public int MovementStyle { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeMovementStyle(pHandle,value);
	} }
    public int NavigationStyle { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeNavigationStyle(pHandle,value);
	} }
    public int RetreatingBehavior { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeRetreatingBehaviour(pHandle,value);
	} }
    public int SightRange { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeSightRange(pHandle,value);
	} }
    public int StandingStyle { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeStandingStyle(pHandle,value);
	} }
    public int TargetInjuredReaction { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeTargetInjuredReaction(pHandle,value);
	} }
    public int TargetLossResponse { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeTargetLossResponse(pHandle,value);
	} }
    public int Teamwork { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeTeamwork(pHandle,value);
	} }
    public int WeaponAccuracy { set {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetDecisionMakerAttributeWeaponAccuracy(pHandle,value);
	} }
  }
}
namespace GTA.value {
  public partial class Weapon {
    private Ped pOwner;
    private GTA.Weapon pID;
    internal Weapon(Ped Owner, GTA.Weapon ID) {
		pOwner = Owner;
		pID = ID;
	}
    public GTA.Weapon Type { get {
				return pID;
			} }
    public GTA.WeaponSlot Slot { get {
		if (pID <= GTA.Weapon.Unarmed) return GTA.WeaponSlot.Unarmed;
		int slot = 0;
		Scripting.GetWeaponTypeSlot((int)pID,out slot);
		return (GTA.WeaponSlot)slot;
	} }
    public bool isPresent { get {
		if (pID == GTA.Weapon.None) return false;
		if (pID == GTA.Weapon.Unarmed) return true;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		return (Scripting.HasCharGotWeapon(pOwner.Handle,(int)pID));
	} }
    public int Ammo { get {
		if (pID == GTA.Weapon.None) return 0;
		if (pID == GTA.Weapon.Unarmed) return 1;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		if (isPresent) {
			int ammo = 0;
			Scripting.GetAmmoInCharWeapon(pOwner.Handle,(int)pID,out ammo);
			return ammo;
		} else {
			return 0;
		}
	} set {
		if (pID <= GTA.Weapon.Unarmed) return;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		if (isPresent) {
			Scripting.SetCharAmmo(pOwner.Handle,(int)pID,value);
		} else {
			Scripting.GiveWeaponToChar(pOwner.Handle,(int)pID,value,0);
		}
	} }
    public int AmmoInClip { get {
		if (pID == GTA.Weapon.None) return 0;
		if (pID == GTA.Weapon.Unarmed) return 1;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		if (Scripting.HasCharGotWeapon(pOwner.Handle,(int)pID)){
			int ammo = 0;
			Scripting.GetAmmoInClip(pOwner.Handle,(int)pID,out ammo);
			return ammo;
		} else {
			return 0;
		}
	} set {
		if (pID <= GTA.Weapon.Unarmed) return;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		if (!Scripting.HasCharGotWeapon(pOwner.Handle,(int)pID)){
			Scripting.GiveWeaponToChar(pOwner.Handle,(int)pID,1,0);
		}
		Scripting.SetAmmoInClip(pOwner.Handle,(int)pID,value);
	} }
    public int MaxAmmo { get {
		if (pID == GTA.Weapon.None) return 0;
		if (pID == GTA.Weapon.Unarmed) return 1;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		int ammo = 0;
		Scripting.GetMaxAmmo(pOwner.Handle,(int)pID,out ammo);
		return ammo;
	} }
    public int MaxAmmoInClip { get {
		if (pID == GTA.Weapon.None) return 0;
		if (pID == GTA.Weapon.Unarmed) return 1;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		int ammo = 0;
		Scripting.GetMaxAmmoInClip(pOwner.Handle,(int)pID,out ammo);
		return ammo;
	} }
    public void Select() {
		if (pID == GTA.Weapon.None) return;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		int w = (int)pID;
		if (!Scripting.HasCharGotWeapon(pOwner.Handle,w)) {
			Scripting.GiveWeaponToChar(pOwner.Handle,w,1,0);
		}
		Scripting.SetCurrentCharWeapon(pOwner.Handle,w,true);
	}
    public void Remove() {
		if (pID <= GTA.Weapon.Unarmed) return;
		if (!pOwner.Exists()) { throw new NonExistingObjectException(); };
		Scripting.RemoveWeaponFromChar(pOwner.Handle,(int)pID);
	}
    public static implicit operator GTA.Weapon(Weapon source) {
		return source.pID;
	}
    public static bool operator ==(Weapon left, Weapon right) {
		if ((object)(left) == null) return ((object)(right) == null);
		if ((object)(right) == null) return false;
		return (left.pID == right.pID);
	}
    public static bool operator !=(Weapon left, Weapon right) {
		return !(left == right);
	}
    public static bool operator ==(GTA.Weapon left, Weapon right) {
		if ((object)(right) == null) return (left == GTA.Weapon.Unarmed);
		return (left == right.pID);
	}
    public static bool operator !=(GTA.Weapon left, Weapon right) {
		return !(left == right);
	}
    public static bool operator ==(Weapon left, GTA.Weapon right) {
		if ((object)(left) == null) return (right == GTA.Weapon.Unarmed);
		return (right == left.pID);
	}
    public static bool operator !=(Weapon left, GTA.Weapon right) {
		return !(left == right);
	}
  }
}
namespace GTA.value {
  public partial class WeaponCollection {
    private Ped ped;
    private Dictionary<GTA.Weapon,GTA.value.Weapon> pWeaponCache;
    internal WeaponCollection(Ped ped) {
		this.ped = ped;
	}
    internal int[] GetAmmoArray() {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		int[] ammo = new int[19] ;
		int amount;
		ammo[0] = 0;
		for (int i = 1; i < 19; i++) {
			if (Scripting.HasCharGotWeapon(ped.Handle,i)) {
				amount = 0;
				if (i > 3) Scripting.GetAmmoInCharWeapon(ped.Handle,i,out amount);
				ammo[i] = (int)amount;
			} else {
				ammo[i] = -1;
			}
		}
		return ammo;
	}
    internal void SetAmmoArray(int[] ammo) {
		if ( ((object)(ammo) == null) || (ammo.Length < 19) ) return;
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		for (int i = 1; i < 19; i++) {
			if (ammo[i] >= 0)	Scripting.GiveWeaponToChar(ped.Handle,i,ammo[i],0);
		}
	}
    public value.Weapon FromType(GTA.Weapon weapon) {
		GTA.value.Weapon w;
		if ((object)(pWeaponCache) == null) {
			pWeaponCache = new Dictionary<GTA.Weapon,GTA.value.Weapon>();
		} else {
			if (pWeaponCache.TryGetValue(weapon, out w)) return w;
		}
		w = new GTA.value.Weapon(ped, weapon);
		pWeaponCache.Add(weapon, w);
		return w;
	}
    public value.Weapon inSlot(GTA.WeaponSlot WeaponSlot) {
		if (WeaponSlot == GTA.WeaponSlot.Unarmed) return Unarmed;
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		int w;
		int p4, p5;
		Scripting.GetCharWeaponInSlot(ped.Handle, (int)WeaponSlot, out w, out p4, out p5);
		if ((int)(w) <= 0) return FromType(GTA.Weapon.None);
		return FromType((GTA.Weapon)w);
	}
    public value.Weapon this[GTA.Weapon index] { get {
		return FromType(index);
	} }
    public value.Weapon Current { get {
		return FromType(CurrentType);
	} }
    public GTA.Weapon CurrentType { get {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		int w;
		Scripting.GetCurrentCharWeapon(ped.Handle,out w);
		return (GTA.Weapon)w;
	} }
    public void Select(GTA.Weapon weapon) {
		FromType(weapon).Select();
	}
    public void RemoveAll() {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		Scripting.RemoveAllCharWeapons(ped.Handle);
	}
    public value.Weapon Unarmed { get { return FromType(GTA.Weapon.Unarmed); } }
    public value.Weapon BaseballBat { get { return FromType(GTA.Weapon.Melee_BaseballBat); } }
    public value.Weapon Knife { get { return FromType(GTA.Weapon.Melee_Knife); } }
    public value.Weapon Grenades { get { return FromType(GTA.Weapon.Thrown_Grenade); } }
    public value.Weapon MolotovCocktails { get { return FromType(GTA.Weapon.Thrown_Molotov); } }
    public value.Weapon Glock { get { return FromType(GTA.Weapon.Handgun_Glock); } }
    public value.Weapon DesertEagle { get { return FromType(GTA.Weapon.Handgun_DesertEagle); } }
    public value.Weapon BasicShotgun { get { return FromType(GTA.Weapon.Shotgun_Basic); } }
    public value.Weapon BarettaShotgun { get { return FromType(GTA.Weapon.Shotgun_Baretta); } }
    public value.Weapon Uzi { get { return FromType(GTA.Weapon.SMG_Uzi); } }
    public value.Weapon MP5 { get { return FromType(GTA.Weapon.SMG_MP5); } }
    public value.Weapon AssaultRifle_AK47 { get { return FromType(GTA.Weapon.Rifle_AK47); } }
    public value.Weapon AssaultRifle_M4 { get { return FromType(GTA.Weapon.Rifle_M4); } }
    public value.Weapon BasicSniperRifle { get { return FromType(GTA.Weapon.SniperRifle_Basic); } }
    public value.Weapon SniperRifle_M40A1 { get { return FromType(GTA.Weapon.SniperRifle_M40A1); } }
    public value.Weapon RocketLauncher { get { return FromType(GTA.Weapon.Heavy_RocketLauncher); } }
    public value.Weapon AnyMelee { get { return inSlot(GTA.WeaponSlot.Melee); } }
    public value.Weapon AnyHandgun { get { return inSlot(GTA.WeaponSlot.Handgun); } }
    public value.Weapon AnyShotgun { get { return inSlot(GTA.WeaponSlot.Shotgun); } }
    public value.Weapon AnySMG { get { return inSlot(GTA.WeaponSlot.SMG); } }
    public value.Weapon AnyAssaultRifle { get { return inSlot(GTA.WeaponSlot.Rifle); } }
    public value.Weapon AnySniperRifle { get { return inSlot(GTA.WeaponSlot.Sniper); } }
    public value.Weapon AnyHeavyWeapon { get { return inSlot(GTA.WeaponSlot.Heavy); } }
    public value.Weapon AnyThrown { get { return inSlot(GTA.WeaponSlot.Thrown); } }
    public static implicit operator GTA.Weapon(WeaponCollection source) {
		if (!source.ped.Exists()) { throw new NonExistingObjectException(); };
		int w;
		Scripting.GetCurrentCharWeapon(source.ped.Handle,out w);
		return (GTA.Weapon)w;
	}
    public static implicit operator GTA.value.Weapon(WeaponCollection source) {
		return source.Current;
	}
  }
}
namespace GTA.value {
  public partial class PedAnimation {
    private Ped ped;
    internal PedAnimation(Ped ped) {
		this.ped = ped;
	}
    public bool isPlaying(GTA.AnimationSet AnimationSet, string AnimationName) {
		if ((object)(AnimationSet) == null) return false;
		return AnimationSet.isPedPlayingAnimation(ped,AnimationName);
	}
    public float GetCurrentAnimationTime(GTA.AnimationSet AnimationSet, string AnimationName) {
		if ((object)(AnimationSet) == null) return 0.0f;
		return AnimationSet.GetPedsCurrentAnimationTime(ped,AnimationName);
	}
    public void WaitUntilFinished(GTA.AnimationSet AnimationSet, string AnimationName) {
		if ((object)(AnimationSet) == null) return;
		while (AnimationSet.isPedPlayingAnimation(ped,AnimationName)) {
			GTA.Game.WaitInCurrentScript(0);
		}
	}
    public void Play(GTA.AnimationSet AnimationSet, string AnimationName, float Speed, AnimationFlags Flags) {
		ped.Task.PlayAnimation(AnimationSet, AnimationName, Speed, Flags);
	}
    public void Play(GTA.AnimationSet AnimationSet, string AnimationName, float Speed) {
		ped.Task.PlayAnimation(AnimationSet, AnimationName, Speed);
	}
  }
}
namespace GTA {
  public partial class AnimationSet {
    private string pName;
    internal void LoadToMemory() {
		string ptr = (pName);
		try {
		   Scripting.RequestAnims(ptr);
		} catch {
		} finally {
			
		}
	}
    internal bool LoadToMemoryNow() {
		string ptr = (pName);
		int tries = 0;
		try {
			Scripting.RequestAnims(ptr);
			while (!Scripting.HaveAnimsLoaded(ptr)) {
				Game.WaitInCurrentScript(0);
				Scripting.RequestAnims(ptr);
				tries++;
				if (tries>100) return false;
			}
		} catch { 
			return false; 
		} finally {
			
		}
		return true;
	}
    public AnimationSet(string ModelName) {
		pName = ModelName;
	}
    public string Name { get {
		return pName;
	} }
    public bool isInMemory { get {
		string ptr = (pName);
		try {
			return Scripting.HaveAnimsLoaded(ptr);
		} finally {
			
		}
	} }
    public void DisposeFromMemoryNow() {
		string ptr = (pName);
		try {
		   Scripting.RemoveAnims(ptr);
		} catch {
		} finally {
			
		}
	}
    public bool isPedPlayingAnimation(Ped ped, string AnimationName) {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		bool res = false;
		string pAnimSet = (pName);
		string pAnimName = (AnimationName);
		try {
			res = Scripting.IsCharPlayingAnim(ped.Handle, pAnimSet, pAnimName);
		} finally {
			
			
		}
		return res;
	}
    public float GetPedsCurrentAnimationTime(Ped ped, string AnimationName) {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		float res = 0.0f;
		string pAnimSet = (pName);
		string pAnimName = (AnimationName);
		try {
			Scripting.GetCharAnimCurrentTime(ped.Handle, pAnimSet, pAnimName, out res);
		} finally {
			
			
		}
		return res;
	}
    public static bool operator ==(AnimationSet left, AnimationSet right) {
		if ((object)(left) == null) return ((object)(right) == null);
		if ((object)(right) == null) return false;
		return (left.Name.Equals(right.Name));
	}
    public static bool operator !=(AnimationSet left, AnimationSet right) {
		return !(left == right);
	}
    public override string ToString() {
		return Name;
	}
  }
}
namespace GTA.value {
  public partial class PedComponent {
    private Ped ped;
    private GTA.PedComponent pID;
    private int GetAvailableTextures(int model) {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetNumberOfCharTextureVariations(ped.Handle, (int)pID, (int)model);
	}
    internal PedComponent(Ped ped, GTA.PedComponent ID) {
			this.ped = ped;
			this.pID = ID;
		}
    public int AvailableModels { get {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetNumberOfCharDrawableVariations(ped.Handle, (int)pID);
	} }
    public int AvailableTextures { get {
		return GetAvailableTextures(ModelIndex);
	} }
    public int ModelIndex { get {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetCharDrawableVariation(ped.Handle, (int)pID);
	} set {
		Change(value, 0);
	} }
    public int TextureIndex { get {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.GetCharTextureVariation(ped.Handle, (int)pID);
	} set {
		Change(ModelIndex, value);
	} }
    public bool isValid(int model, int texture) {
		if ( (model < 0) || (model >= AvailableModels) ) return false;
		if ( (texture < 0) || (texture >= GetAvailableTextures(model)) ) return false;
		return true;
	}
    public void Change(int model, int texture) {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		if ( (model < 0) || (model >= AvailableModels) ) throw new ArgumentOutOfRangeException("ModelIndex");
		if ( (texture < 0) || (texture >= GetAvailableTextures(model)) ) throw new ArgumentOutOfRangeException("TextureIndex");
		Scripting.SetCharComponentVariation(ped.Handle, (int)pID, (int)model, (int)texture);
	}
    public void ChangeIfValid(int ModelIndex, int TextureIndex) {
			if (!isValid(ModelIndex,TextureIndex)) return;
			Change(ModelIndex,TextureIndex);
		}
    public void SetToDefault() {
			ChangeIfValid(0,0);
		}
    public static implicit operator GTA.PedComponent(PedComponent source) {
		return source.pID;
	}
    public static bool operator ==(PedComponent left, PedComponent right) {
		if ((object)(left) == null) return ((object)(right) == null);
		if ((object)(right) == null) return false;
		return (left.pID == right.pID);
	}
    public static bool operator !=(PedComponent left, PedComponent right) {
		return !(left == right);
	}
    public static bool operator ==(GTA.PedComponent left, PedComponent right) {
		if ((object)(right) == null) return false;
		return (left == right.pID);
	}
    public static bool operator !=(GTA.PedComponent left, PedComponent right) {
		return !(left == right);
	}
    public static bool operator ==(PedComponent left, GTA.PedComponent right) {
		if ((object)(left) == null) return false;
		return (right == left.pID);
	}
    public static bool operator !=(PedComponent left, GTA.PedComponent right) {
		return !(left == right);
	}
  }
  public partial class PedComponentCollection {
    private Ped ped;
    private Dictionary<GTA.PedComponent,GTA.value.PedComponent> pComponentCache;
    private value.PedComponent Component(GTA.PedComponent component) {
		GTA.value.PedComponent comp;
		if ((object)(pComponentCache) == null) {
			pComponentCache = new Dictionary<GTA.PedComponent,GTA.value.PedComponent>();
		} else {
			if (pComponentCache.TryGetValue(component, out comp)) return comp;
		}
		comp = new GTA.value.PedComponent(ped, component);
		pComponentCache.Add(component, comp);
		return comp;
	}
    internal PedComponentCollection(Ped ped) {
			this.ped = ped;
		}
    public value.PedComponent this[GTA.PedComponent index] { get {
				return Component(index);
			} }
    public value.PedComponent Head { get { return Component(GTA.PedComponent.Head); } }
    public value.PedComponent UpperBody { get { return Component(GTA.PedComponent.UpperBody); } }
    public value.PedComponent LowerBody { get { return Component(GTA.PedComponent.LowerBody); } }
    public value.PedComponent Bags { get { return Component(GTA.PedComponent.Bags); } }
    public value.PedComponent Hand { get { return Component(GTA.PedComponent.Hand); } }
    public value.PedComponent Feet { get { return Component(GTA.PedComponent.Feet); } }
    public value.PedComponent Jacket { get { return Component(GTA.PedComponent.Jacket); } }
    public value.PedComponent Hair { get { return Component(GTA.PedComponent.Hair); } }
    public value.PedComponent Teeth { get { return Component(GTA.PedComponent.Teeth); } }
    public value.PedComponent Face { get { return Component(GTA.PedComponent.Face); } }
  }
}
namespace GTA.value {
  public partial class PedSkin {
    private PedComponentCollection pComponent;
    internal Ped ped;
    internal PedSkin(Ped ped) {
			this.ped = ped;
		}
    public value.PedComponentCollection Component { get {
		if ((object)(pComponent) == null) pComponent = new PedComponentCollection(ped);
		return pComponent;
	} }
    public virtual GTA.Model Model { get {
		return ped.Model;
	} }
    public virtual SkinTemplate Template { get {
		return new SkinTemplate(this);
	} set {
		if (Model.Hash != value.Model.Hash) throw new Exception("The model of a Ped cannot be changed!");
		value.ApplyToPed(ped);
	} }
    public int GetPropIndex(PedProp proptype) {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		int value = 0;
		Scripting.GetCharPropIndex2(ped.Handle, (int)proptype, out value);
		return value;
	}
    public void SetPropIndex(PedProp proptype, int index) {
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SetCharPropIndex(ped.Handle, (int)proptype, (int)index);
	}
    public static implicit operator SkinTemplate(PedSkin source) {
		return source.Template;
	}
  }
  public partial class PlayerSkin : PedSkin {
    private Player player;
    internal PlayerSkin(Player player) : base(player.Character) {
		this.player = player;
	}
    public override GTA.Model Model { get { return base.Model; } }
    public override SkinTemplate Template { get { return base.Template; } set {
		if ((object)(value) == null)
			player.Model = new GTA.Model("PLAYER");
		else
			value.ApplyToPlayer(player);
	} }
  }
}
namespace GTA {
  public partial class SkinTemplate {
    private GTA.Model pModel;
    private int[] PropIndices;
    private int[] ComponentModel;
    private int[] ComponentTexture;
    private void Initialize() {
		pModel = GTA.Model.Null;
		PropIndices = new int[PROP_COUNT] ;
		ComponentModel = new int[COMPONENT_COUNT] ;
		ComponentTexture = new int[COMPONENT_COUNT] ;
	}
    internal static int PROP_COUNT = 20;
    internal static int COMPONENT_COUNT = 20;
    internal SkinTemplate(value.PedSkin skin) {
		Initialize();
		FromPedSkin(skin);
	}
    internal void FromPedSkin(value.PedSkin sk) {
		if ((object)(sk) == null) return;
		if (!sk.ped.Exists()) { throw new NonExistingObjectException(); };
		int i;
		pModel = sk.Model;
		for (i=0; i<PROP_COUNT; i++) {
			PropIndices[i] = sk.GetPropIndex((PedProp)i); 
		}
		for (i=0; i<COMPONENT_COUNT; i++) {
			
			
			
			
			ComponentModel[i] = Scripting.GetCharDrawableVariation(sk.ped.Handle, (int)i);
			ComponentTexture[i] = Scripting.GetCharTextureVariation(sk.ped.Handle, (int)i);
		}
	}
    internal void ApplyToPed(Ped ped) {
		if ((object)(ped) == null) return;
		if (!ped.Exists()) { throw new NonExistingObjectException(); };
		value.PedSkin sk = ped.Skin;
		int i;
		
		for (i=0; i<PROP_COUNT; i++) {
			sk.SetPropIndex((PedProp)i, PropIndices[i]);
		}
		for (i=0; i<COMPONENT_COUNT; i++) {
			
			
			Scripting.SetCharComponentVariation(ped.Handle, (int)i, (int)ComponentModel[i], (int)ComponentTexture[i]);
		}
		
	}
    internal void ApplyToPlayer(Player player) {
		player.Model = pModel;
		ApplyToPed(player.Character);
	}
    public SkinTemplate() {
		Initialize();
	}
    public GTA.Model Model { get {
		return pModel;
	} set {
		pModel = value;
	} }
    public int GetPropIndex(PedProp proptype) {
			return PropIndices[(int)proptype];
		}
    public void SetPropIndex(PedProp proptype, int index) {
			PropIndices[(int)proptype] = index;
		}
    public int GetComponentModel(PedComponent component) {
			return ComponentModel[(int)component];
		}
    public void SetComponentModel(PedComponent component, int model) {
			ComponentModel[(int)component] = model;
		}
    public int GetComponentTexture(PedComponent component) {
			return ComponentTexture[(int)component];
		}
    public void SetComponentTexture(PedComponent component, int texture) {
			ComponentTexture[(int)component] = texture;
		}
    public void SetComponent(PedComponent component, int model, int texture) {
			SetComponentModel(component, model);
			SetComponentTexture(component, texture);
		}
    public override string ToString() {
		System.Text.StringBuilder sb = new System.Text.StringBuilder();
		sb.Append(pModel.ToString());
		sb.Append(";");
		for (int i = 0; i < PROP_COUNT; i++) {
			if (i > 0) sb.Append("_");
			sb.Append(Helper.ToShortestHex(PropIndices[i]));
		}
		sb.Append(";");
		for (int i = 0; i < COMPONENT_COUNT; i++) {
			if (i > 0) sb.Append("_");
			sb.Append(Helper.ToShortestHex(ComponentModel[i]));
		}
		sb.Append(";");
		for (int i = 0; i < COMPONENT_COUNT; i++) {
			if (i > 0) sb.Append("_");
			sb.Append(Helper.ToShortestHex(ComponentTexture[i]));
		}
		return sb.ToString();
	}
    public static SkinTemplate FromString(string input) {
		string[] segs = input.Split(';');
		if (segs.Length < 4) return null;
		SkinTemplate res = new SkinTemplate();
		res.Model = GTA.Model.FromString(segs[0]);
		
		string[] vals = segs[1].Split('_');
		for (int i = 0; i < System.Math.Min(vals.Length,PROP_COUNT); i++) {
			res.PropIndices[i] = Helper.HexToInteger(vals[i]);
		}

		vals = segs[2].Split('_');
		for (int i = 0; i < System.Math.Min(vals.Length,COMPONENT_COUNT); i++) {
			res.ComponentModel[i] = Helper.HexToInteger(vals[i]);
		}

		vals = segs[3].Split('_');
		for (int i = 0; i < System.Math.Min(vals.Length,COMPONENT_COUNT); i++) {
			res.ComponentTexture[i] = Helper.HexToInteger(vals[i]);
		}
		return res;
	}
  }
}
namespace GTA.value {
  public partial class VehicleDoor {
    private Vehicle vehicle;
    private GTA.VehicleDoor door;
    internal VehicleDoor(Vehicle vehicle, GTA.VehicleDoor door) {
		this.vehicle = vehicle;
		this.door = door;
	}
    public GTA.VehicleDoor Index { get {
		return door;
	} }
    public float Angle { get {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		float a;
		Scripting.GetDoorAngleRatio(vehicle.Handle, (int)door, out a);
		return a;
	} set {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		if (value > 1.0f) value = 1.0f;
		if (value > 0.001f)
			Scripting.ControlCarDoor(vehicle.Handle, (int)door, 1, value);
		else 
			Close();
	} }
    public bool isFullyOpen { get {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarDoorFullyOpen(vehicle.Handle,(int)door);
	} }
    public bool isOpen { get {
		return (Angle > 0.001f);
	} set {
		if (value)
			Open();
		else 
			Close();
	} }
    public bool isDamaged { get {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsCarDoorDamaged(vehicle.Handle,(int)door);
	} }
    public void Open() {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		Scripting.OpenCarDoor(vehicle.Handle,(int)door);
	}
    public void Close() {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		Scripting.ShutCarDoor(vehicle.Handle,(int)door);
	}
    public void Break() {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		Scripting.BreakCarDoor(vehicle.Handle,(int)door, false);
	}
    public static implicit operator GTA.VehicleDoor(GTA.value.VehicleDoor source) {
		return source.door;
	}
  }
}
namespace GTA.value {
  public partial class VehicleExtra {
    private Vehicle vehicle;
    private int pID;
    internal VehicleExtra(Vehicle vehicle, int ExtraID) {
		this.vehicle = vehicle;
		this.pID = ExtraID;
	}
    public int ID { get {
				return pID;
			} }
    public bool Enabled { get {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.IsVehicleExtraTurnedOn(vehicle.Handle, (int)pID);
	} set {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		Scripting.TurnOffVehicleExtra(vehicle.Handle, pID, !value);
	} }
  }
}
namespace GTA {
  public partial class SettingsFile {
    private string pFilename;
    private System.Collections.Generic.Dictionary<string,SettingCategory> categories;
    private bool bChanged;
    private string pLastValueName;
    private bool bAddNextLine;
    private string CurrentCategory;
    private void ParseLine(string DataLine) {
		try {
         DataLine = DataLine.Trim();
         if (DataLine.StartsWith("/") || DataLine.StartsWith("'") || DataLine.StartsWith("#")) return;
			if (DataLine.StartsWith("[")) {
				int sPos = DataLine.IndexOf("]");
				if (sPos<=1) return;
				CurrentCategory = DataLine.Substring(1,sPos-1);
				return;
			}
			int eq = DataLine.IndexOf("=");
			if (eq <= 0) return;
			string name = DataLine.Substring(0, eq).Trim();
			string val;
			if (eq < DataLine.Length-1) {
				val = DataLine.Substring(eq+1).Trim();
				if (val.EndsWith("\\n\\")) {
					pLastValueName = name;
					bAddNextLine = true;
					if (val.Length > 3)
						val = val.Substring(0,val.Length-3);
					else
						val = String.Empty;
				}
				val = val.Replace("\\n",Environment.NewLine);
				val = val.Replace("#\\#n#","\\n");
			} else {
				val = String.Empty;
			}
			
			GetCategory(CurrentCategory).SetValue(name, val);
			
		} catch (System.Exception) {  }
	}
    private void ParseAddLine(string DataLine) {
		bAddNextLine = false;
		try {
         DataLine = DataLine.Trim();

			if (DataLine.Length > 0) {
				if (DataLine.EndsWith("\\n\\")) {
					
					bAddNextLine = true;
					if (DataLine.Length > 3)
						DataLine = DataLine.Substring(0,DataLine.Length-3);
					else
						DataLine = String.Empty;
				}
				DataLine = DataLine.Replace("\\n",Environment.NewLine);
				DataLine = DataLine.Replace("#\\#n#","\\n");
			} else {
				DataLine = String.Empty;
			}
			SetValue(CurrentCategory, pLastValueName, GetValueString(pLastValueName, CurrentCategory, String.Empty) + Environment.NewLine + DataLine);
		} catch (System.Exception) {  }
	}
    private void SaveCategory(System.Text.StringBuilder sb, string CategoryName) {
		string[] vals = GetValueNames(CategoryName);
		if (vals.Length == 0) return;
		string val;
		sb.AppendLine();
		if (CategoryName.Length > 0) sb.AppendLine("[" + CategoryName + "]");
		for (int i = 0; i < vals.Length; i++) {
			val = GetValueString(vals[i], CategoryName, String.Empty);
			val = val.Replace("\\n","#\\#n#");
			val = val.Replace("\r",String.Empty);
			val = val.Replace("\n","\\n");
			sb.AppendLine(vals[i] + "=" + val);
		}
	}
    private SettingCategory GetCategory(string Name) {
		string id = Name.ToLower();
		if (categories.ContainsKey(id)) {
			return categories[id];
		} else {
			SettingCategory cat = new SettingCategory(Name);
			categories[id] = cat;
			return cat;
		}
	}
    internal SettingsFile(string Filename) {
		pFilename = Filename;
		categories = new System.Collections.Generic.Dictionary<string,SettingCategory>();
		bChanged = false;
	}
    public static SettingsFile Open(string Filename) {
		return ContentCache.GetINI(Filename);
	}
    public string Filename { get {
				return pFilename;
			} }
    public void Clear() {
		categories.Clear();
		bChanged = true;
		bAddNextLine = false;
	}
    public void Load() {
		Clear();
		string[] Lines = Helper.StringToLines(Helper.FileToString(Filename, System.Text.Encoding.ASCII));
		
		CurrentCategory = String.Empty;
		for (int i = 0; i < Lines.Length; i++) {
			if (!bAddNextLine)
				ParseLine(Lines[i]);
			else
				ParseAddLine(Lines[i]);
		}
		bChanged = false;
	}
    public string[] GetCategoryNames() {
		List<string> list = new List<string>();
		
		foreach (KeyValuePair<string,SettingCategory> kvp in categories) {
			if (kvp.Key.Length > 0) list.Add(kvp.Value.Name);
		}
		list.Sort();
		list.Insert(0, String.Empty);
		return list.ToArray();
	}
    public string[] GetValueNames(string Category) {
		return GetCategory(Category).GetValueNames();
	}
    public string[] GetValueNames() { return GetValueNames(String.Empty); }
    public Vector3 GetValueVector3(string OptionName, string Category, Vector3 DefaultValue) {
		string val = GetValueString(OptionName, Category, String.Empty);
		return Helper.StringToVector3(val, DefaultValue);
	}
    public Vector3 GetValueVector3(string OptionName, string Category) {
			return GetValueVector3(OptionName, Category, new Vector3());
		}
    public Vector3 GetValueVector3(string OptionName) {
			return GetValueVector3(OptionName, String.Empty, new Vector3());
		}
    public bool GetValueBool(string OptionName, string Category, bool DefaultValue) {
		string val = GetValueString(OptionName, Category, String.Empty);
		return Helper.StringToBoolean(val, DefaultValue);
	}
    public bool GetValueBool(string OptionName, bool DefaultValue) {
			return GetValueBool(OptionName, String.Empty, DefaultValue);
		}
    public float GetValueFloat(string OptionName, string Category, float DefaultValue) {
		string val = GetValueString(OptionName, Category, String.Empty);
		return Helper.StringToFloat(val, DefaultValue);
	}
    public float GetValueFloat(string OptionName, float DefaultValue) {
			return GetValueFloat(OptionName, String.Empty, DefaultValue);
		}
    public int GetValueInteger(string OptionName, string Category, int DefaultValue) {
		string val = GetValueString(OptionName, Category, String.Empty);
		return Helper.StringToInteger(val, DefaultValue);
	}
    public int GetValueInteger(string OptionName, int DefaultValue) {
			return GetValueInteger(OptionName, String.Empty, DefaultValue);
		}
    public string GetValueString(string OptionName, string Category, string DefaultValue) {
		return GetCategory(Category).GetValue(OptionName,DefaultValue);
	}
    public string GetValueString(string OptionName, string Category) {
		return GetValueString(OptionName, Category, String.Empty);
		
		
		
	}
    public string GetValueString(string OptionName) {
		return GetValueString(OptionName, String.Empty, String.Empty);
	}
    public System.Windows.Forms.Keys GetValueKey(string OptionName, string Category, System.Windows.Forms.Keys DefaultValue) {
		string val = GetValueString(OptionName, Category, String.Empty);
		
		return Host.Got(Helper.StringToKey(val, DefaultValue));
	}
    public System.Windows.Forms.Keys GetValueKey(string OptionName, System.Windows.Forms.Keys DefaultValue) {
			return GetValueKey(OptionName, String.Empty, DefaultValue);
		}
    public GTA.Model GetValueModel(string OptionName, string Category, GTA.Model DefaultValue) {
		string val = GetValueString(OptionName, Category, String.Empty);
		return Helper.StringToModel(val,DefaultValue);
	}
    public GTA.Model GetValueModel(string OptionName, GTA.Model DefaultValue) {
			return GetValueModel(OptionName, String.Empty, DefaultValue);
		}
    public GTA.Model GetValueModel(string OptionName, string Category) {
			return GetValueModel(OptionName, Category, new GTA.Model(0));
		}
    public GTA.Model GetValueModel(string OptionName) {
			return GetValueModel(OptionName, String.Empty, new GTA.Model(0));
		}
    public bool Save() {
		if (!bChanged) return true;
		if (SaveCopyTo(Filename)) {
			bChanged = false;
			return true;
		} else {
			return false;
		}
	}
    public bool SaveCopyTo(string Filename) {
		System.Text.StringBuilder sb = new System.Text.StringBuilder();
		string[] cats = GetCategoryNames();
		for (int i = 0; i < cats.Length; i++) {
			SaveCategory(sb, cats[i]);
		}
		return Helper.StringToFile(Filename, sb.ToString(), System.Text.Encoding.ASCII);
	}
    public void SetValue(string OptionName, string Category, Vector3 Value) {
		SetValue(OptionName, Category, Value.ToString(", ", 4));
	}
    public void SetValue(string OptionName, string Category, bool Value) {
		SetValue(OptionName, Category, Value.ToString());
	}
    public void SetValue(string OptionName, string Category, float Value) {
		SetValue(OptionName, Category, Helper.FloatToString(Value,4));
	}
    public void SetValue(string OptionName, string Category, int Value) {
		SetValue(OptionName, Category, Value.ToString());
	}
    public void SetValue(string OptionName, string Category, string Value) {
		GetCategory(Category).SetValue(OptionName, Value);
		bChanged = true;
	}
    public void SetValue(string OptionName, string Category, System.Windows.Forms.Keys Value) {
		SetValue(OptionName, Category, Value.ToString());
	}
    public void SetValue(string OptionName, string Category, GTA.Model Value) {
		SetValue(OptionName, Category, Value.ToString());
	}
    public void SetValue(string OptionName, Vector3 Value) { SetValue(OptionName, String.Empty, Value); }
    public void SetValue(string OptionName, bool Value) { SetValue(OptionName, String.Empty, Value); }
    public void SetValue(string OptionName, float Value) { SetValue(OptionName, String.Empty, Value); }
    public void SetValue(string OptionName, int Value) { SetValue(OptionName, String.Empty, Value); }
    public void SetValue(string OptionName, string Value) { SetValue(OptionName, String.Empty, Value); }
    public void SetValue(string OptionName, System.Windows.Forms.Keys Value) { SetValue(OptionName, String.Empty, Value); }
    public void SetValue(string OptionName, GTA.Model Value) { SetValue(OptionName, String.Empty, Value); }
  }
  internal partial class SettingValue {
    public string Name;
    public string Value;
    public SettingValue(string name, string value) {
			this.Name = name;
			this.Value = value;
		}
  }
  internal partial class SettingCategory {
    public string Name;
    public System.Collections.Generic.Dictionary<string,SettingValue> values;
    public SettingCategory(string name) {
			this.Name = name;
			values = new System.Collections.Generic.Dictionary<string,SettingValue>();
		}
    public string GetValue(string Name, string DefaultValue) {
			if (((object)(Name) == null) || (Name.Length == 0)) return DefaultValue;
			string id = Name.ToLower();
			if (!values.ContainsKey(id)) return DefaultValue;
			return values[id].Value;
		}
    public void SetValue(string Name, string Value) {
			if (((object)(Name) == null) || (Name.Length == 0)) return;
			string id = Name.ToLower();
			if (values.ContainsKey(id))
				values[id].Value = Value;
			else
				values[id] = new SettingValue(Name, Value);
		}
    public string[] GetValueNames() {
			List<string> list = new List<string>();
			foreach (KeyValuePair<string,SettingValue> kvp in values) {
				list.Add(kvp.Value.Name);
			}
			
			return list.ToArray();
		}
  }
}
namespace GTA {
  public partial class Timer {
    private int pStartTime;
    private int pStoppedElapsedTime;
    private int pLastTick;
    private int pInterval;
    private bool bRunning;
    private bool bHandled;
    private int CurrentTime { get {
		
		
		
		return Game.GameTime;
	} }
    private void EachTick(object sender, EventArgs e) {
		int t = CurrentTime;
		if (pLastTick + pInterval < t) {
			pLastTick = t;
			Tick(this,e);
		}
	}
    private void CheckHandler() {
		bool newHandled = (bRunning && (pInterval >= 0));
		if (newHandled == bHandled) return;
		bHandled = newHandled;
		if (newHandled)
			Script.cur.EachTick += new EventHandler(EachTick);
		else
			Script.cur.EachTick -= new EventHandler(EachTick);
	}
    private void InitValues() {
		pStartTime = CurrentTime;
		pInterval = -1;
		pLastTick = 0;
		pStoppedElapsedTime = 0;
		bRunning = false;
		bHandled = false;
	}
    public Timer(int Interval, bool StartNow) {
		InitValues();
		pInterval = Interval;
		if (StartNow) Start();
	}
    public Timer(int Interval) {
		InitValues();
		pInterval = Interval;
	}
    public Timer() {
		InitValues();
	}
    public event EventHandler Tick;
    public int ElapsedTime { get {
		if (bRunning)
			return (CurrentTime-pStartTime);
		else
			return pStoppedElapsedTime;
	} }
    public bool isRunning { get { return bRunning; } }
    public int Interval { get {	return pInterval;	} set {
		pInterval = value;
		CheckHandler();
	} }
    public void Start() {
		pStartTime = CurrentTime;
		pLastTick = pStartTime;
		bRunning = true;
		CheckHandler();
	}
    public void Stop() {
		if (!bRunning) return;
		bRunning = false;
		pStoppedElapsedTime = (CurrentTime-pStartTime);
		CheckHandler();
	}
    protected virtual void OnTick(EventArgs e) {
			Tick(this, e);
		}
  }
}
namespace GTA {
  public partial class Light {
    private System.Drawing.Color pColor;
    private bool bEnabled;
    private float pRange;
    private float pIntensity;
    private Vector3 pPosition;
    private void PerFrameDrawing(object sender, EventArgs e) {
		World.DrawLight(pPosition, pColor, pRange, pIntensity);
	}
    public Light(System.Drawing.Color Color, float Range, float Intensity, Vector3 Position) {
			bEnabled = false;
			pColor = Color;
			pRange = Range;
			pIntensity = Intensity;
			pPosition = Position;
		}
    public Light(System.Drawing.Color Color, float Range, float Intensity) {
			bEnabled = false;
			pColor = Color;
			pRange = Range;
			pIntensity = Intensity;
			pPosition = new Vector3();
		}
    public Light() {
			bEnabled = false;
			pColor = System.Drawing.Color.White;
			pRange = 3.0F;
			pIntensity = 50.0F;
			pPosition = new Vector3();
		}
    public bool Enabled { get {
				return bEnabled;
			} set {
		if (bEnabled == value) return;
		if (value) 
			Script.cur.PerFrameScriptDrawing += new EventHandler(PerFrameDrawing);
		else
			Script.cur.PerFrameScriptDrawing -= new EventHandler(PerFrameDrawing);
		bEnabled = value;
	} }
    public void Disable() {
			Enabled = false;
		}
    public System.Drawing.Color Color { get {
				return pColor;
			} set {
				pColor = value;
			} }
    public Vector3 Position { get {
				return pPosition;
			} set {
				pPosition = value;
			} }
    public float Range { get {
				return pRange;
			} set {
				pRange = value;
			} }
    public float Intensity { get {
				return pIntensity;
			} set {
				pIntensity = value;
			} }
  }
}
namespace GTA {
  public partial class ScriptedFire : GTA.@base.HandleObject, GTA.@base.iDeletable {
    internal ScriptedFire(int Handle) : base(Handle) {
	}
    internal override bool InternalCheckExists() {
		if (pHandle == 0) return false;
		try {
			return Scripting.DoesScriptFireExist(pHandle);
		} catch {
			return false;
		}
	}
    public Vector3 Position { get {
		if (!this.Exists()) { throw new NonExistingObjectException(); };
		float x,y,z;
		Scripting.GetScriptFireCoords(pHandle,out x,out y,out z);
		return new Vector3(x,y,z);
	} }
    public virtual void Delete() {
		if (!this.Exists()) return ;
		SetExistsFalse();
		if (pHandle == 0) return;
		Scripting.RemoveScriptFire(pHandle);
	}
  }
}
namespace GTA {
  public partial struct Viewport : System.IEquatable<Viewport> {
    private int m_X;
    private int m_Y;
    private int m_Width;
    private int m_Height;
    private float m_MinZ;
    private float m_MaxZ;
    public int X { get {
		return m_X;
	} set {
		m_X = value;
	} }
    public int Y { get {
		return m_Y;
	} set {
		m_Y = value;
	} }
    public int Width { get {
		return m_Width;
	} set {
		m_Width = value;
	} }
    public int Height { get {
		return m_Height;
	} set {
		m_Height = value;
	} }
    public float MinZ { get {
		return m_MinZ;
	} set {
		m_MinZ = value;
	} }
    public float MaxZ { get {
		return m_MaxZ;
	} set {
		m_MaxZ = value;
	} }
    public Viewport(int x, int y, int width, int height) : this(x, y, width, height, 0f, 1f) {
	}
    public Viewport(int x, int y, int width, int height, float minZ, float maxZ) { m_X = x; m_Y = y; m_Width = width; m_Height = height; m_MinZ = minZ; m_MaxZ = maxZ;
	}
    public static bool operator ==(Viewport left, Viewport right) {
		return Viewport.Equals( left, right );
	}
    public static bool operator !=(Viewport left, Viewport right) {
		return !Viewport.Equals( left, right );
	}
    public override string ToString() {
		return String.Format( CultureInfo.CurrentCulture, "X:{0} Y:{1} Width:{2} Height:{3} MinZ:{4} MaxZ:{5}",
			X, Y, Width, Height, MinZ, MaxZ );
	}
    public override int GetHashCode() {
		return m_X.GetHashCode() + m_Y.GetHashCode() + m_Width.GetHashCode()
			 + m_Height.GetHashCode() + m_MinZ.GetHashCode() + m_MaxZ.GetHashCode();
	}
    public override bool Equals(object value) {
		if( value == null )
			return false;

		if( value.GetType() != GetType() )
			return false;

		return Equals( (Viewport)( value ) );
	}
    public bool Equals(Viewport value) {
		return ( m_X == value.m_X && m_Y == value.m_Y && m_Width == value.m_Width
			 && m_Height == value.m_Height && m_MinZ == value.m_MinZ && m_MaxZ == value.m_MaxZ );
	}
    public static bool Equals(ref Viewport value1, ref Viewport value2) {
		return ( value1.m_X == value2.m_X && value1.m_Y == value2.m_Y && value1.m_Width == value2.m_Width
			 && value1.m_Height == value2.m_Height && value1.m_MinZ == value2.m_MinZ && value1.m_MaxZ == value2.m_MaxZ );
	}
  }
}
namespace GTA.Multiplayer {
  public partial class Team {
    private int pID;
    public Team(int ID) {
		
		this.pID = ID;
	}
    public int ID { get {
		return pID;
	} }
    public int MemberCount { get {
		return Scripting.GetNoOfPlayersInTeam(pID);
	} }
    public int ColorID { get {
		int pCol = 0;
		Scripting.GetTeamColour(pID,out pCol);
		return pCol;
	} set {
		Scripting.SetTeamColour(pID,value);
	} }
    public System.Drawing.Color Color { get {
		int R = 0; int G = 0; int B = 0;
		Scripting.GetTeamRGBColour(pID,out R,out G,out B);
		return System.Drawing.Color.FromArgb(R,G,B);
	} }
    public GTA.RelationshipGroup RelationshipGroup { get {
				if (ID < 0) return GTA.RelationshipGroup.Player;
				return (GTA.RelationshipGroup)((int)(GTA.RelationshipGroup.NetworkTeam_1) + ID);
			} }
    public static bool operator ==(Team left, Team right) {
			if (Object.ReferenceEquals(left,null)) return Object.ReferenceEquals(right,null);
			if (Object.ReferenceEquals(right,null)) return false;
			return (left.ID == right.ID);
		}
    public static bool operator !=(Team left, Team right) {
			return !(left == right);
		}
  }
}
namespace GTA {
  public partial class Garage {
    private string pName;
    internal Garage(string Name) {
		this.pName = Name;
	}
    public string Name { get {
				return pName;
			} }
    public bool DontAffectCamera { set {
		string ptr = (pName);
		try {
			Scripting.SetGarageLeaveCameraAlone(ptr,value);
		} finally {
			
		}
	} }
    public GarageType Type { set {
		string ptr = (pName);
		try {
			Scripting.ChangeGarageType(ptr,(int)value);
		} finally {
			
		}
	} }
    public bool isClosed { get {
		bool res = true;
		string ptr = (pName);
		try {
			res = Scripting.IsGarageClosed(ptr);
		} finally {
			
		}
		return res;
	} }
    public bool isOpen { get {
		bool res = false;
		string ptr = (pName);
		try {
			res = Scripting.IsGarageOpen(ptr);
		} finally {
			
		}
		return res;
	} }
    public void Open() {
		string ptr = (pName);
		try {
			Scripting.OpenGarage(ptr);
		} finally {
			
		}
	}
    public void Close() {
		string ptr = (pName);
		try {
			Scripting.CloseGarage(ptr);
		} finally {
			
		}
	}
    public bool isVehicleInside(Vehicle vehicle) {
		if (!vehicle.Exists()) { throw new NonExistingObjectException(); };
		bool res = false;
		string ptr = (pName);
		try {
			res = Scripting.IsCarInGarageArea(ptr, vehicle.Handle);
		} finally {
			
		}
		return res;
	}
    public Vehicle[] GetVehiclesInside() {
		List<Vehicle> list = new List<Vehicle>();
		foreach (Vehicle v in World.GetAllVehicles()) {
			if (isVehicleInside(v)) {
				list.Add(v);
			}
		}
		return list.ToArray();
	}
    public static void AbortAllGarageActivity() {
		Scripting.AbortAllGarageActivity();
	}
    public static bool operator ==(Garage left, Garage right) {
			if (Object.ReferenceEquals(left,null)) return Object.ReferenceEquals(right,null);
			if (Object.ReferenceEquals(right,null)) return false;
			return (left.Name == right.Name);
		}
    public static bool operator !=(Garage left, Garage right) {
			return !(left == right);
		}
  }
}
namespace GTA {
  public partial class Game {
    static Game() { pVersion = GTA.GameVersion.UnknownVersion; pGlobals = new value.Globals(); }
    private Game() { }
    private static value.Globals pGlobals;
    private static string pInstallFolder = "";
    private static string pExecutableFile = "";
    private static GTA.GameVersion pVersion;
    private static System.Drawing.Size pResolution;
    private static void GetMovement(out int x, out int y) { int x2, y2; Scripting.GetPositionOfAnalogueSticks(0, out x, out y, out x2, out y2); }
    internal static bool isRankedMultiplayer { get {
		return Scripting.NetworkIsGameRanked();
	} }
    internal static bool CanWaitNow { get {
		Script scr = RemoteScriptDomain.Instance.CurrentScript;
		if ((object)(scr) != null) {
			return scr.CanWaitNow;
		}
		
		return false;
	} }
    internal static void PerFrame() {
		pResolution = new System.Drawing.Size(0,0);
	}
    internal static bool isPlayerActive(int PlayerID) {
		return Scripting.IsNetworkPlayerActive(PlayerID);
	}
    internal static void Test() {
		
		
		
		
		

		
		
		
		
		
		
		Blip w = GetWaypoint();
		

		

		
		
		

		

		
		
		
		
		
		
		
		
		
		
		
		
		
		

		
		
		
		
		
		
		
		
		

		
		
		

		

		

		
		
		
		
		
		
		
		
		
		
		
		
		
		

		

		
		
		
		
		
		
		
		
		
		

		
		
		
		
		

		
		
		
		
		

		

		
		
		
		

		
		


		
		
		
		

		

		

		

		
		
		

		
		
		
		
		
		
		
		
		
		
		

		
		
		
		
		
		
		
		
		
		
		

		
		
	}
    internal static void Log(string Text) {
		NetHook.Log(Text);
	}
    public static string InstallFolder { get {
				return pInstallFolder;
			} }
    public static string ExecutableFile { get {
				return pExecutableFile;
			} }
    public static GTA.GameVersion Version { get {
				return pVersion;
			} }
    public static GTA.GameEpisode CurrentEpisode { get {
		return (GTA.GameEpisode)Scripting.GetCurrentEpisode();
	} }
    public static GTA.@base.Console Console { get {
		return NetHook.Console;
	} }
    public static GTA.@base.Mouse Mouse { get {
		return NetHook.Mouse;
	} }
    public static value.Globals Globals { get {
		return pGlobals;
	} }
    public static System.Drawing.Size Resolution { get {
		if (pResolution.Width > 0) return pResolution;
		int x = 0; int y = 0;
		Scripting.GetScreenResolution(out x,out y);
		pResolution = new System.Drawing.Size(x,y);
		return pResolution;
	} }
    public static bool isFullscreen { get {
		return (Resolution == Resolution);
		
		
		
		
	} }
    public static bool isMultiplayer { get {
		return Scripting.NetworkIsSessionStarted(); 
	} }
    public static GTA.NetworkMode NetworkMode { get {
		if (!isMultiplayer) return GTA.NetworkMode.Singleplayer;
		if (isRankedMultiplayer) return GTA.NetworkMode.MultiplayerLiveRanked;
		if (Scripting.IsInLanMode() == 1)
			return GTA.NetworkMode.MultiplayerLAN;
		else
			return GTA.NetworkMode.MultiplayerLive;
	} }
    public static GTA.GameMode MultiplayerGameMode { get {
		return (GTA.GameMode)Scripting.NetworkGetGameMode();
	} }
    public static int PlayerCount { get {
		return Scripting.GetNumberOfPlayers();
	} }
    public static int GameTime { get {
		int g;
		Scripting.GetGameTimer(out g);
		return g;
	} }
    public static float LastFrameTime { get {
		float f;
		Scripting.GetFrameTime(out f);
		return f;
	} }
    public static float FPS { get {
		return (1.0f/LastFrameTime);
	} }
    public static GTA.Player LocalPlayer { get {
		return ContentCache.GetPlayer(Scripting.GetPlayerId());
	} }
    public static GTA.Player[] PlayerList { get {
		if ((!isMultiplayer) || (PlayerCount == 1)) return new GTA.Player[] {LocalPlayer};
		List<GTA.Player> list = new List<GTA.Player>();
		for (int i = 0; i < 32; i++) {
			if (isPlayerActive(i))
				list.Add(ContentCache.GetPlayer(i));
		}
		return list.ToArray();
	} }
    public static GTA.Camera DefaultCamera { get {
		int cam;
		Scripting.GetGameCamChild(out cam);
		return ContentCache.GetCamera(cam, false);
	} }
    public static GTA.Camera CurrentCamera { get {
		int cam;
		Scripting.GetRootCam(out cam);
		return ContentCache.GetCamera(cam, false);
	} }
    public static GTA.RadioStation RadioStation { get {
		return (GTA.RadioStation)Scripting.GetPlayerRadioStationIndex();
	} set {
		Scripting.RetuneRadioToStationIndex((int)value);
	} }
    public static bool isMinigameInProgress { get {
		return Scripting.IsMinigameInProgress();
	} set {
		Scripting.SetMinigameInProgress(value);
	} }
    public static bool AllowEmergencyServices { set {
		Scripting.AllowEmergencyServices(value);
	} }
    public static bool DisableMaxAmmoLimit { set {
		Scripting.EnableMaxAmmoCap(!value);
	} }
    public static bool LoadAllPathNodes { set {
		Scripting.LoadAllPathNodes(value);
		
		
		
	} }
    public static bool MadDrivers { set {
		Scripting.SwitchMadDrivers(value);
	} }
    public static float RadarZoom { set {
		Scripting.SetRadarZoom(value);
	} }
    public static float TimeScale { set {
		Scripting.SetTimeScale(value);
	} }
    public static float WantedMultiplier { set {
		Scripting.SetWantedMultiplier(value);
	} }
    public static Blip GetWaypoint() {
		int bt = (int)8; 

		for (int i = 0; i<10; i++) {
		bt=(int)i;
		
		int b = Scripting.GetFirstBlipInfoId(bt);
		while (Scripting.DoesBlipExist(b)) {
			
				if (Scripting.GetBlipSprite(b) == 8) { 
					
					return ContentCache.GetBlip(b, false);
				}
			
			b = Scripting.GetNextBlipInfoId(bt);
		}

		}

		return null;
	}
    public static bool isKeyPressed(System.Windows.Forms.Keys Key) {
		return NetHook.isKeyPressed(Key);
	}
    public static bool isGameKeyPressed(GameKey Key) {
		if ((int)(Key) < 1000) {
			return Scripting.IsControlPressed(0, (int)Key);
		} else {
			int x = 0; int y = 0;
			GetMovement(out x,out y);
			switch (Key) {
				case GameKey.MoveForward: return (y < -32);
				case GameKey.MoveBackward: return (y > 32);
				case GameKey.MoveLeft: return (x < -32);
				case GameKey.MoveRight: return (x > 32);
			}
			return false;
		}
	}
    public static GameKeyDirection CurrentGameKeyDirection { get {
		int x = 0; int y = 0;
		GetMovement(out x, out y);

		GameKeyDirection dir = GameKeyDirection.None;
		if (x < -32) dir = dir | GameKeyDirection.Left;
		if (x > 32) dir = dir | GameKeyDirection.Right;
		if (y < -32) dir = dir | GameKeyDirection.Forward;
		if (y > 32) dir = dir | GameKeyDirection.Backwards;
		return dir;
	} }
    public static void DisplayText(string Text, int Duration) {
		NetHook.DisplayText(Text, Duration);
		
		
		
	}
    public static void DisplayText(string Text) {
		DisplayText(Text, 2000);
	}
    public static void DoAutoSave() {
		Scripting.DoAutoSave();
	}
    public static void FadeScreenIn(int time) {
		FadeScreenIn(time,false);
	}
    public static void FadeScreenIn(int time, bool WaitUntilDone) {
		Scripting.DoScreenFadeIn(time);
		if (WaitUntilDone) WaitInCurrentScript(time);
	}
    public static void FadeScreenOut(int time) {
		FadeScreenOut(time,false);
	}
    public static void FadeScreenOut(int time, bool WaitUntilDone) {
		Scripting.DoScreenFadeOut(time);
		if (WaitUntilDone) WaitInCurrentScript(time);
	}
    public static void PlayAudioEvent(string EventName) {
		string ptr = (EventName);
		Scripting.PlayAudioEvent(ptr);
		
	}
    public static void PlayGameSound(string SoundName) {
		string ptr = (SoundName);
		Scripting.PlaySound(-1, ptr);
		
	}
    public static void PlayFrontendSound(string SoundName) {
		string ptr = (SoundName);
		Scripting.PlaySoundFrontend(-1, ptr);
		
	}
    public static void PlayPhoneKeypadTone(int KeyNum, bool fast) {
		if ((KeyNum<0) || (KeyNum>11)) return;
		int sid = (int)Scripting.GetSoundId();
		if (fast)
			Scripting.PlaySoundFrontend(sid, "PHONE_PRESS_KEY_SPEED");
		else
			Scripting.PlaySoundFrontend(sid, "PHONE_PRESS_KEY");
		switch (KeyNum) {
			case 0:
				Scripting.SetVariableOnSound(sid, "Number", 10.0f);
				break;
		   case 11:
				Scripting.SetVariableOnSound(sid, "Number", 11.0f);
				break;
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
				Scripting.SetVariableOnSound(sid, "Number", (float)(KeyNum-1));
				break;
		}
		Scripting.ReleaseSoundId(sid);
	}
    public static void PlayPhoneKeypadTone(int KeyNum) {
		PlayPhoneKeypadTone(KeyNum, false);
	}
    public static void ShowSaveMenu() {
		Scripting.ActivateSaveMenu();
	}
    public static void PlayCreditsMusic() {
		Scripting.StartEndCreditsMusic();
	}
    public static void StopCreditsMusic() {
		Scripting.StopEndCreditsMusic();
	}
    public static void PreviewRingtone(int RingtoneID) {
		Scripting.PreviewRingtone(RingtoneID);
	}
    public static void StopRingtonePreview() {
		Scripting.StopPreviewRingtone();
	}
    public static void SendChatMessage(string Text) {
		string ptr = (Text);
		try {
			Scripting.NetworkSendTextChat(Scripting.GetPlayerId(), ptr);
		} finally {
			
		}
	}
    public static int GetIntegerStatistic(IntegerStatistic stat) {
		return Scripting.GetIntStat((int)stat);
	}
    public static void SetIntegerStatistic(IntegerStatistic stat, int value) {
		Scripting.SetIntStat((int)stat,value);
	}
    public static float GetFloatStatistic(FloatStatistic stat) {
		return Scripting.GetFloatStat((int)stat);
	}
    public static void SetFloatStatistic(FloatStatistic stat, float value) {
		Scripting.SetFloatStat((int)stat,value);
	}
    public static bool isScriptRunning(string ScriptName) {
		string ptr = (ScriptName);
		try {
			if (!Scripting.DoesScriptExist(ptr)) return false;
			if (Scripting.GetNumberOfInstancesOfStreamedScript(ptr) <= 0) return false;
			return true;
		} finally {
			
		}
	}
    public static Script GetScript(string GUID) {
		return GetScript(new Guid(GUID));
	}
    public static Script GetScript(Guid GUID) {
		return Script.Find(GUID);
	}
    public static bool isScriptRunning(Guid GUID) {
		return Script.Find(GUID) != null;
	}
    public static void Pause() {
		Scripting.PauseGame();
	}
    public static void Unpause() {
		Scripting.UnPauseGame();
	}
    public static bool Paused { get {
		return Scripting.IsPauseMenuActive();
	} set {
		if (value) {
			Scripting.PauseGame();
		} else {
			Scripting.UnPauseGame();
		}
	} }
    public static void WaitInCurrentScript(int ms) {
		Script scr = RemoteScriptDomain.Instance.CurrentScript;
		if ((object)(scr) != null) { 
			scr.Wait(ms);
			return;
		}
		
	}
    public static int GenerateHash(string input) {
		string ptr = (input);
		int res = (int)(Scripting.GetHashKey(ptr)); 
		
		return res;
	}
    public static GTA.Vector3 HeadingToDirection(float Heading) {
		
		
		
		
		
		
		return Helper.HeadingToDirection(Heading);
	}
    public static bool Exists(@base.Object o) {
		if ((object)(o) == null) return false;
		return o.Exists();
	}
  }
}
namespace GTA {
  public partial class ConfigItemAttribute : System.Attribute {
    private string pName;
    public ConfigItemAttribute() {
			pName = String.Empty;
		}
    public ConfigItemAttribute(string Name) {
			pName = Name;
		}
    public string Name { get {
				return pName;
			} }
  }
  public partial class SerializableEventArgs : EventArgs {
  }
  public delegate void SerializableEventHandler(System.Object sender, SerializableEventArgs e);
  public partial class KeyEventArgs : SerializableEventArgs {
    private System.Windows.Forms.Keys pKey;
    internal KeyEventArgs(System.Windows.Forms.Keys Key) {
			pKey = Key;
		}
    public System.Windows.Forms.Keys Key { get {
				return (pKey & System.Windows.Forms.Keys.KeyCode);
			} }
    public System.Windows.Forms.Keys KeyWithModifiers { get {
				return pKey;
			} }
    public bool Shift { get {
				return ((pKey & System.Windows.Forms.Keys.Shift) != System.Windows.Forms.Keys.None);
			} }
    public bool Control { get {
				return ((pKey & System.Windows.Forms.Keys.Control) != System.Windows.Forms.Keys.None);
			} }
    public bool Alt { get {
				return ((pKey & System.Windows.Forms.Keys.Alt) != System.Windows.Forms.Keys.None);
			} }
    public bool isModifier { get {
				switch (Key) {
					case System.Windows.Forms.Keys.ShiftKey: return true;
					case System.Windows.Forms.Keys.LShiftKey: return true;
					case System.Windows.Forms.Keys.RShiftKey: return true;
					case System.Windows.Forms.Keys.ControlKey: return true;
					case System.Windows.Forms.Keys.LControlKey: return true;
					case System.Windows.Forms.Keys.RControlKey: return true;
					case System.Windows.Forms.Keys.Menu: return true;
					case System.Windows.Forms.Keys.LMenu: return true;
					case System.Windows.Forms.Keys.RMenu: return true;
				}
				return false;
			} }
    public System.Windows.Forms.MouseButtons MouseButton { get {
				switch (Key) {
					case System.Windows.Forms.Keys.LButton: return System.Windows.Forms.MouseButtons.Left;
					case System.Windows.Forms.Keys.RButton: return System.Windows.Forms.MouseButtons.Right;
					case System.Windows.Forms.Keys.MButton: return System.Windows.Forms.MouseButtons.Middle;
					case System.Windows.Forms.Keys.XButton1: return System.Windows.Forms.MouseButtons.XButton1;
					case System.Windows.Forms.Keys.XButton2: return System.Windows.Forms.MouseButtons.XButton2;
				}
				return System.Windows.Forms.MouseButtons.None;
			} }
    public bool isMouseButton { get {
				return (MouseButton != System.Windows.Forms.MouseButtons.None);
			} }
  }
  public delegate void KeyEventHandler(System.Object sender, KeyEventArgs e);
  public partial class MouseEventArgs : SerializableEventArgs {
    private bool bMouseVisible;
    private System.Windows.Forms.MouseButtons pButton;
    private System.Drawing.PointF pLocation;
    internal MouseEventArgs(bool isMouseVisible, System.Drawing.PointF Location, System.Windows.Forms.MouseButtons Button) {
			bMouseVisible = isMouseVisible;
			pLocation = Location;
			pButton = Button;
		}
    public bool isMouseVisible { get {
				return bMouseVisible;
			} }
    public System.Windows.Forms.MouseButtons Button { get {
				return pButton;
			} }
    public System.Drawing.PointF Location { get {
				return pLocation;
			} }
    public float X { get {
				return pLocation.X;
			} }
    public float Y { get {
				return pLocation.Y;
			} }
    public System.Drawing.Point PixelLocation { get {
		return new System.Drawing.Point((int)Graphics.ConvertUnitsToPixelX(pLocation.X), (int)Graphics.ConvertUnitsToPixelY(pLocation.Y));
	} }
  }
  public delegate void MouseEventHandler(System.Object sender, MouseEventArgs e);
  public partial class ParameterCollection : GTA.@base.ReadOnlyCollection<string> {
    public ParameterCollection(string[] Parameters) {
		pAddRange(Parameters);
	}
    public int ToInteger(int index) {
		if ((index < 0) || (index >= Count)) return 0;
		return Helper.StringToInteger(this[index], 0);
	}
    public float ToFloat(int index) {
		if ((index < 0) || (index >= Count)) return 0.0f;
		return Helper.StringToFloat(this[index], 0.0f);
	}
    public Vector3 ToVector3(int firstIndex) {
		Vector3 val = new Vector3();
		val.X = ToFloat(firstIndex);
		val.Y = ToFloat(firstIndex+1);
		val.Z = ToFloat(firstIndex+2);
		return val;
	}
    public GTA.Model ToModel(int index) {
		if ((index < 0) || (index >= Count)) return 0;
		return Helper.StringToModel(this[index],new Model(0));
	}
    public string ToString(int index) {
		if ((index < 0) || (index >= Count)) return String.Empty;
		return this[index];
	}
  }
  public partial class ObjectCollection : GTA.@base.ReadOnlyCollection<System.Object> {
    public ObjectCollection(System.Object[] Objects) {
		pAddRange(Objects);
	}
    public T Convert<T>(int index) {
		if ((index < 0) || (index >= Count)) return default(T); 
		try {
			return (T)(this[index]); 
		} catch {
			return default(T); 
		}
	}
  }
  public partial class ConsoleEventArgs : SerializableEventArgs {
    private string pCommand;
    private ParameterCollection pParameter;
    internal ConsoleEventArgs(string Command, string[] Parameter) {
		pCommand = Command;
		pParameter = new ParameterCollection(Parameter);
	}
    public string Command { get { return pCommand; } }
    public ParameterCollection Parameter { get { return pParameter; } }
    public int ParameterCount { get { return pParameter.Count; } }
    public override string ToString() {
			if (pParameter.Count > 0)
				return pCommand + " _ " + String.Join(" _ ", pParameter.ToArray());
			else
				return pCommand;
		}
  }
  public delegate void ConsoleEventHandler(System.Object sender, ConsoleEventArgs e);
  public partial class ScriptCommandEventArgs : SerializableEventArgs {
    private Script pSender;
    private string pCommand;
    private ObjectCollection pParameters;
    internal ScriptCommandEventArgs(Script sender, string Command, System.Object[] Parameter) {
		pSender = sender;
		pCommand = Command;
		pParameters = new ObjectCollection(Parameter);
	}
    public Script sender { get { return pSender; } }
    public string Command { get { return pCommand; } }
    public ObjectCollection Parameters { get { return pParameters; } }
    public int ParameterCount { get { return pParameters.Count; } }
    public override string ToString() {
			if (pParameters.Count > 0)
				return pCommand + " (" + ParameterCount.ToString() + " Parameters)";
			else
				return pCommand;
		}
  }
  public delegate void ScriptCommandEventHandler(System.Object sender, ScriptCommandEventArgs e);
  public partial class PhoneDialEventArgs : SerializableEventArgs {
    private string pPhoneNumber;
    internal PhoneDialEventArgs(string PhoneNumber) {
			pPhoneNumber = PhoneNumber;
		}
    public string PhoneNumber { get {
				return pPhoneNumber;
			} }
  }
  public delegate void PhoneDialEventHandler(System.Object sender, PhoneDialEventArgs e);
  public partial class GraphicsEventArgs : SerializableEventArgs {
    private GTA.Graphics pGraphics;
    internal GraphicsEventArgs(GTA.Graphics Graphics) {
			pGraphics = Graphics;
		}
    public GTA.Graphics Graphics { get {
				return pGraphics;
			} }
  }
  public delegate void GraphicsEventHandler(System.Object sender, GraphicsEventArgs e);
  internal partial class RemoteEventArgs : SerializableEventArgs {
    private GTA.RemoteEvent pEventID;
    private System.Object[] pArguments;
    internal RemoteEventArgs(RemoteEvent EventID, params System.Object[] Arguments) {
			pEventID = EventID;
			pArguments = Arguments;
		}
    public RemoteEvent EventID { get { return pEventID; } }
    public System.Object[] ArgumentArray { get {	return pArguments; } }
    public int ArgumentCount { get {	return pArguments.Length; } }
    public System.Object Argument(int index) {
			if ((index < 0) || (index >= ArgumentCount)) return null;
			return pArguments[index];
		}
  }
  internal delegate void RemoteEventHandler(System.Object sender, RemoteEventArgs e);
  public partial class ObjectEventArgs : SerializableEventArgs {
    private System.Object pObject;
    internal ObjectEventArgs(System.Object obj_) {
			pObject = obj_;
		}
    public System.Object Object { get {
				return pObject;
			} }
  }
  public delegate void ObjectEventHandler(System.Object sender, ObjectEventArgs e);
  public delegate void KeyPressDelegate();
  public delegate void ConsoleCommandDelegate(ParameterCollection Parameter);
  public delegate void ScriptCommandDelegate(Script sender, ObjectCollection Parameter);
  public delegate void PhoneDialDelegate();
  public partial struct BoundKeyItem {
    public System.Windows.Forms.Keys Key;
    public KeyPressDelegate Delegate;
    public BoundKeyItem(System.Windows.Forms.Keys key, KeyPressDelegate deleg) {
			Key = key;
			Delegate = deleg;
		}
  }
  public partial struct BoundCommandItem {
    public string Command;
    public string CommandPretty;
    public ConsoleCommandDelegate Delegate;
    public string HelpText;
    public BoundCommandItem(string command, ConsoleCommandDelegate deleg, string helpText) {
			CommandPretty = command;
			Command = command.ToLower();
			Delegate = deleg;
			HelpText = helpText.Replace("\r",String.Empty).Replace("\n"," ");
			
		}
  }
  public partial struct BoundScriptCommandItem {
    public string Command;
    public ScriptCommandDelegate Delegate;
    public BoundScriptCommandItem(string command, ScriptCommandDelegate deleg) {
			Command = command.ToLower();
			Delegate = deleg;
		}
  }
  public partial struct BoundPhoneNumberItem {
    public string PhoneNumber;
    public PhoneDialDelegate Delegate;
    public BoundPhoneNumberItem(string phoneNumber, PhoneDialDelegate deleg) {
			PhoneNumber = phoneNumber;
			Delegate = deleg;
		}
  }
  public partial class NonExistingObjectException : System.Exception {
    internal static string DEFAULT_MESSAGE = "Invalid call to an obj_ that doesn't exist anymore!";
    public NonExistingObjectException() : base(DEFAULT_MESSAGE) {
		}
    public NonExistingObjectException(string message) : base(message) {
		}
  }
}
namespace GTA {
  internal partial class ContentCache {
    private static int MAX_FIRES = 100;
    private ContentCache() { }
    private static Dictionary<int,Player> PlayerCache = new Dictionary<int,Player>();
    private static Dictionary<int,Ped> PedCache = new Dictionary<int,Ped>();
    private static Dictionary<int,Vehicle> VehicleCache = new Dictionary<int,Vehicle>();
    private static Dictionary<int,GTA.Object> ObjectCache = new Dictionary<int,GTA.Object>();
    private static Dictionary<int,Pickup> PickupCache = new Dictionary<int,Pickup>();
    private static Dictionary<int,Group> GroupCache = new Dictionary<int,Group>();
    private static Dictionary<int,Blip> BlipCache = new Dictionary<int,Blip>();
    private static Dictionary<int,Camera> CameraCache = new Dictionary<int,Camera>();
    private static Dictionary<string,SettingsFile> iniCache = new Dictionary<string,SettingsFile>();
    private static List<ScriptedFire> FireCache = new List<ScriptedFire>();
    private static List<@base.iDeletable> DeleteCache = new List<@base.iDeletable>();
    private static List<int> DeleteCueue = new List<int>();
    private static Dictionary<string,System.Object> metadata = new Dictionary<string,object>();
    private static void DeleteStuff() {
		try {

			for (int i = DeleteCache.Count-1; i >= 0; i--) {
				DeleteCache[i].Delete();
			}
			DeleteCache.Clear();

		} catch{}
	}
    private static void RemoveNonExisting<T>(List<T> list) where T : GTA.@base.Object {
		for (int i = list.Count-1; i >= 0; i--) {
			if (!list[i].Exists()) {
				list.RemoveAt(i);
				;
			}
		}
	}
    private static void RemoveNonExisting<T>(Dictionary<int,T> list) where T : GTA.@base.Object {
		foreach (KeyValuePair<int,T> kvp in list) {
			if (!kvp.Value.Exists()) {
				DeleteCueue.Add(kvp.Key);
				;
			}
		}
		if (DeleteCueue.Count > 0) {
			for (int i = 0; i < DeleteCueue.Count; i++) {
				list.Remove(DeleteCueue[i]);
			}
			DeleteCueue.Clear();
		}
	}
    public static void RemoveNonExisting() {
		RemoveNonExisting(PedCache);
		RemoveNonExisting(VehicleCache);
		RemoveNonExisting(ObjectCache);
		RemoveNonExisting(PickupCache);
		RemoveNonExisting(GroupCache); 
		RemoveNonExisting(BlipCache);
		RemoveNonExisting(CameraCache);
		RemoveNonExisting(FireCache);
	}
    public static void RemoveAll(bool deletestuff) {
		SaveINIs();
		if (deletestuff) { 
			DeleteStuff();
		}
		PedCache.Clear();
		VehicleCache.Clear();
		ObjectCache.Clear();
		PickupCache.Clear();
		GroupCache.Clear();
		BlipCache.Clear();
		CameraCache.Clear();
		FireCache.Clear();

		PlayerCache.Clear();
		iniCache.Clear();
		DeleteCache.Clear();
		metadata.Clear();
	}
    public static void AddPlayer(GTA.Player x) {
		if (PlayerCache.ContainsKey(x.ID)) return;
		PlayerCache.Add(x.ID, x);
		;
	}
    public static GTA.Player GetPlayer(int ID) {
		GTA.Player x;
		if (PlayerCache.TryGetValue(ID, out x)) return x;
		x = new GTA.Player(ID);
		PlayerCache.Add(x.ID, x);
		;
		return x;
	}
    public static void RemovePlayer(int ID) {
		PlayerCache.Remove(ID);
	}
    public static void RemovePlayer(GTA.Player x) {
		RemovePlayer(x.ID);
	}
    public static void AddPed(GTA.Ped x) {
		if (PedCache.ContainsKey(x.Handle)) return;
		PedCache.Add(x.Handle, x);
		;
	}
    public static GTA.Ped GetPed(int Handle) {
		if (Handle == 0) return null;
		GTA.Ped x;
		if (PedCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Ped(Handle);
		PedCache.Add(x.Handle, x);
		;
		return x;
	}
    public static void RemovePed(int Handle) {
		PedCache.Remove(Handle);
	}
    public static void RemovePed(GTA.Ped x) {
		RemovePed(x.Handle);
	}
    public static void AddVehicle(GTA.Vehicle x) {
		if (VehicleCache.ContainsKey(x.Handle)) return;
		VehicleCache.Add(x.Handle, x);
		;
	}
    public static GTA.Vehicle GetVehicle(int Handle) {
		if (Handle == 0) return null;
		GTA.Vehicle x;
		if (VehicleCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Vehicle(Handle);
		VehicleCache.Add(x.Handle, x);
		;
		return x;
	}
    public static void RemoveVehicle(int Handle) {
		VehicleCache.Remove(Handle);
	}
    public static void RemoveVehicle(GTA.Vehicle x) {
		RemoveVehicle(x.Handle);
	}
    public static void AddObject(GTA.Object x) {
		if (ObjectCache.ContainsKey(x.Handle)) return;
		ObjectCache.Add(x.Handle, x);
		;
	}
    public static GTA.Object GetObject(int Handle) {
		if (Handle == 0) return null;
		GTA.Object x;
		if (ObjectCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Object(Handle);
		ObjectCache.Add(x.Handle, x);
		;
		return x;
	}
    public static void RemoveObject(int Handle) {
		ObjectCache.Remove(Handle);
	}
    public static void RemoveObject(GTA.Object x) {
		RemoveObject(x.Handle);
	}
    public static void AddPickup(GTA.Pickup x) {
		if (PickupCache.ContainsKey(x.Handle)) return;
		PickupCache.Add(x.Handle, x);
		;
	}
    public static GTA.Pickup GetPickup(int Handle) {
		if (Handle == 0) return null;
		GTA.Pickup x;
		if (PickupCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Pickup(Handle);
		PickupCache.Add(x.Handle, x);
		;
		return x;
	}
    public static void RemovePickup(int Handle) {
		PickupCache.Remove(Handle);
	}
    public static void RemovePickup(GTA.Pickup x) {
		RemovePickup(x.Handle);
	}
    public static void AddGroup(GTA.Group x, bool CreatedByMe) {
		if (GroupCache.ContainsKey(x.Handle)) return;
		GroupCache.Add(x.Handle, x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
	}
    public static GTA.Group GetGroup(int Handle, bool CreatedByMe) {
		if (Handle == 0) return null;
		GTA.Group x;
		if (GroupCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Group(Handle);
		GroupCache.Add(x.Handle, x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
		return x;
	}
    public static void RemoveGroup(int Handle) {
		GroupCache.Remove(Handle);
	}
    public static void RemoveGroup(GTA.Group x) {
		RemoveGroup(x.Handle);
	}
    public static void AddBlip(GTA.Blip x, bool CreatedByMe) {
		if (BlipCache.ContainsKey(x.Handle)) return;
		BlipCache.Add(x.Handle, x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
	}
    public static GTA.Blip GetBlip(int Handle, bool CreatedByMe) {
		if (Handle == 0) return null;
		GTA.Blip x;
		if (BlipCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Blip(Handle);
		BlipCache.Add(x.Handle, x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
		return x;
	}
    public static void RemoveBlip(int Handle) {
		BlipCache.Remove(Handle);
	}
    public static void RemoveBlip(GTA.Blip x) {
		RemoveBlip(x.Handle);
	}
    public static void AddCamera(GTA.Camera x, bool CreatedByMe) {
		if (CameraCache.ContainsKey(x.Handle)) return;
		CameraCache.Add(x.Handle, x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
	}
    public static GTA.Camera GetCamera(int Handle, bool CreatedByMe) {
		if (Handle == 0) return null;
		GTA.Camera x;
		if (CameraCache.TryGetValue(Handle, out x)) return x;
		x = new GTA.Camera(Handle);
		CameraCache.Add(x.Handle, x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
		return x;
	}
    public static void RemoveCamera(int Handle) {
		CameraCache.Remove(Handle);
	}
    public static void RemoveCamera(GTA.Camera x) {
		RemoveCamera(x.Handle);
	}
    public static void AddINI(GTA.SettingsFile x) {
		string low = x.Filename.ToLower();
		if (iniCache.ContainsKey(low)) return;
		iniCache.Add(low, x);
		;
	}
    public static GTA.SettingsFile GetINI(string Filename) {
		if (((object)(Filename) == null) || (Filename.Length == 0)) return null;
		string low = Filename.ToLower();
		GTA.SettingsFile x;
		if (iniCache.TryGetValue(low, out x)) return x;
		x = new GTA.SettingsFile(Filename);
		iniCache.Add(low, x);
		;
		return x;
	}
    public static void RemoveINI(string Filename) {
		iniCache.Remove(Filename.ToLower());
	}
    public static void RemoveINI(GTA.SettingsFile x) {
		RemoveINI(x.Filename);
	}
    public static void SaveINIs() {
		foreach (KeyValuePair<string, GTA.SettingsFile> kvp in iniCache) {
			kvp.Value.Save();
		}
	}
    public static void AddFire(GTA.ScriptedFire x, bool CreatedByMe) {
		if (FireCache.Contains(x)) return;
		FireAmountCheck();
		FireCache.Add(x);
		if (CreatedByMe) DeleteCache.Add(x);
		;
		
	}
    public static GTA.ScriptedFire GetFire(int Handle, bool CreatedByMe) {
		if (Handle == 0) return null;

		for (int i = 0; i < FireCache.Count; i++) {
			if (FireCache[i].Handle == Handle) return FireCache[i];
		}
		FireAmountCheck();
		GTA.ScriptedFire x = new GTA.ScriptedFire(Handle);
		FireCache.Add(x);
		if (CreatedByMe) DeleteCache.Add(x);
		
		;
		return x;
	}
    public static void RemoveFire(int Handle) {
		
		for (int i = 0; i < FireCache.Count; i++) {
			if (FireCache[i].Handle == Handle) {
				FireCache.RemoveAt(i);
				return;
			}
		}
	}
    public static void RemoveFire(GTA.ScriptedFire x) {
		
		FireCache.Remove(x);
	}
    public static void FireAmountCheck() {
		while (FireCache.Count >= MAX_FIRES) {
			FireCache[0].Delete();
			FireCache.RemoveAt(0);
		}
	}
    public static System.Object GetMetaData(int ItemHandle, string ValueName) {
			string id = ItemHandle.ToString() + "#" + ValueName.ToLower();
			if (!metadata.ContainsKey(id)) return null;
			try {
				return metadata[id];
			} catch {
				return null;
			}
		}
    public static void SetMetaData(int ItemHandle, string ValueName, System.Object Value) {
			string id = ItemHandle.ToString() + "#" + ValueName.ToLower();
			metadata[id] = Value;
		}
    public static bool HasMetaData(int ItemHandle, string ValueName) {
			string id = ItemHandle.ToString() + "#" + ValueName.ToLower();
			return metadata.ContainsKey(id);
		}
  }
}
namespace GTA {
  public partial class Helper {
    private Helper() {}
    internal static string vbCr = new string( (char)13 , 1);
    internal static string vbLf = new string( (char)10 , 1);
    internal static System.Globalization.CultureInfo CultureIV = System.Globalization.CultureInfo.InvariantCulture;
    internal static System.Random Random = new System.Random();
    internal static System.Drawing.Point SubtractPoint(System.Drawing.Point left, System.Drawing.Point right) {
			return new System.Drawing.Point(left.X-right.X, left.Y-right.Y);
		}
    internal static System.Drawing.PointF SubtractPoint(System.Drawing.PointF left, System.Drawing.PointF right) {
			return new System.Drawing.PointF(left.X-right.X, left.Y-right.Y);
		}
    internal static System.Drawing.Point AddPoint(System.Drawing.Point left, System.Drawing.Point right) {
			return new System.Drawing.Point(left.X+right.X, left.Y+right.Y);
		}
    internal static System.Drawing.PointF AddPoint(System.Drawing.PointF left, System.Drawing.PointF right) {
			return new System.Drawing.PointF(left.X+right.X, left.Y+right.Y);
		}
    internal static bool PointInRect(System.Drawing.Point pt, System.Drawing.Rectangle rect) {
			if ((pt.X < rect.X) || (pt.Y < rect.Y)) return false;
			if ((pt.X > rect.Right) || (pt.Y > rect.Bottom)) return false;
			return true;
		}
    internal static bool PointInRect(System.Drawing.PointF pt, System.Drawing.RectangleF rect) {
			if ((pt.X < rect.X) || (pt.Y < rect.Y)) return false;
			if ((pt.X > rect.Right) || (pt.Y > rect.Bottom)) return false;
			return true;
		}
    internal static bool isKeyPressedAsync(System.Windows.Forms.Keys key) { return Host.Key((int)key); }
    internal static string[] StringToLines(string Input) {
		if (((object)(Input) == null) || (Input.Length == 0)) return new string[0] ;
		return Input.Replace(vbCr,String.Empty).Split(new string[] {vbLf}, StringSplitOptions.RemoveEmptyEntries);
	}
    internal static string[] GetResourceNames(System.Type SameNamespaceAs) {
      return SameNamespaceAs.Assembly.GetManifestResourceNames();
	}
    internal static System.IO.Stream GetResourceStream(string ResourceName, System.Type SameNamespaceAs) {
         
		string dotted = "." + ResourceName;
      string[] items = GetResourceNames(SameNamespaceAs);
		for (int i = 0; i < items.Length; i++) {
			if ( (items[i].Equals(ResourceName, StringComparison.InvariantCultureIgnoreCase)) || (items[i].EndsWith(dotted, StringComparison.InvariantCultureIgnoreCase)) ) {
				return SameNamespaceAs.Assembly.GetManifestResourceStream(items[i]);
			}
		}
		if (false) NetHook.Log("Resource '" + ResourceName + "' not found in Namespace '" + SameNamespaceAs.FullName + "'!");
      return null;
	}
    internal static Byte[] GetResourceData(string ResourceName, System.Type SameNamespaceAs) {
		System.IO.Stream s = GetResourceStream(ResourceName, SameNamespaceAs);
      if ( ((object)(s) == null) || (s.Length == 0) ) return new Byte[0] ;
      Byte[] Data = new Byte[(int)s.Length] ;
      s.Read(Data, 0, (int)s.Length);
      return Data;
	}
    internal static string GetResourceString(string ResourceName, System.Type SameNamespaceAs, System.Text.Encoding optEncoding) {
		if ((object)(optEncoding) == null) optEncoding = System.Text.Encoding.ASCII;
      return optEncoding.GetString(GetResourceData(ResourceName, SameNamespaceAs));
	}
    internal static string CleanPhoneNumber(string PhoneNumber) {
		return PhoneNumber.ToUpper()
		.Replace(" ",String.Empty).Replace("-",String.Empty).Replace("+","0")
		.Replace("A","2").Replace("B","2").Replace("C","2")
		.Replace("D","3").Replace("E","3").Replace("F","3")
		.Replace("G","4").Replace("H","4").Replace("I","4")
		.Replace("J","5").Replace("K","5").Replace("L","5")
		.Replace("M","6").Replace("N","6").Replace("O","6")
		.Replace("P","7").Replace("Q","7").Replace("R","7").Replace("S","7")
		.Replace("T","8").Replace("U","8").Replace("V","8")
		.Replace("W","9").Replace("X","9").Replace("Y","9").Replace("Z","9");
	}
    internal static System.Windows.Forms.Keys RemoveRedundantKeyModifiers(System.Windows.Forms.Keys key) {
		switch (key & System.Windows.Forms.Keys.KeyCode) {
			case System.Windows.Forms.Keys.ShiftKey:
			case System.Windows.Forms.Keys.LShiftKey:
			case System.Windows.Forms.Keys.RShiftKey:
				return key & ~System.Windows.Forms.Keys.Shift;
			case System.Windows.Forms.Keys.ControlKey:
			case System.Windows.Forms.Keys.LControlKey:
			case System.Windows.Forms.Keys.RControlKey:
				return key & ~System.Windows.Forms.Keys.Control;
			case System.Windows.Forms.Keys.Menu:
			case System.Windows.Forms.Keys.LMenu:
			case System.Windows.Forms.Keys.RMenu:
				return key & ~System.Windows.Forms.Keys.Alt;
		}
		return key;
	}
    internal static string ToHex(int Input, int Digits) {
		return Input.ToString("X"+Digits.ToString());
	}
    internal static string ToHex(int Input) {
		return ToHex(Input,8);
	}
    internal static string ToShortestHex(int Input) {
		if (Input < 0) return ToHex(Input,8);
		if (Input < 256) return ToHex(Input,2);
		if (Input < 65536) return ToHex(Input,4);
		if (Input < 16777216) return ToHex(Input,6);
		return ToHex(Input,8);
	}
    internal static int HexToInteger(string hex) {
		return Convert.ToInt32(hex, 16);
	}
    internal static float Vector2Length(float X, float Y) {
		return (float)System.Math.Sqrt( (X*X) + (Y*Y) ) ;
	}
    internal static void EnforceCultureUS() {
		System.Threading.Thread.CurrentThread.CurrentCulture = new System.Globalization.CultureInfo("en-US");
		System.Threading.Thread.CurrentThread.CurrentUICulture = new System.Globalization.CultureInfo("en-US");
	}
    public static GTA.Model StringToModel(string Input, GTA.Model DefaultValue) {
		if (((object)(Input) == null) || (Input.Length == 0)) return DefaultValue;

		
		if (Input.StartsWith("&H",StringComparison.InvariantCultureIgnoreCase) || Input.StartsWith("0x",StringComparison.InvariantCultureIgnoreCase)) {
			if (Input.Length < 3) return DefaultValue;
			try {
				return new Model(HexToInteger(Input.Substring(2)));
			} catch {
				return DefaultValue;
			}
		}
		
		int num = 0;
		if (int.TryParse(Input, NumberStyles.Integer, CultureIV, out num)) return new Model(num);
		
		return new Model(Input);
	}
    public static System.Windows.Forms.Keys StringToKey(string Input, System.Windows.Forms.Keys DefaultValue) {
		if (((object)(Input) == null) || (Input.Length == 0)) return DefaultValue;
		System.Windows.Forms.Keys res = DefaultValue;
		try {
			res = (System.Windows.Forms.Keys)System.Enum.Parse(typeof(System.Windows.Forms.Keys), Input.Trim(), true);
		} catch {
			return DefaultValue;
		}
		return res;
	}
    public static Vector3 StringToVector3(string Input, Vector3 DefaultValue) {
		if (((object)(Input) == null) || (Input.Length == 0)) return DefaultValue;
		string[] words = Input.Split(new string[] {","," "}, StringSplitOptions.RemoveEmptyEntries);
		if (words.Length < 3) return DefaultValue;
		Vector3 res = DefaultValue;
		float f = 0.0F;
		if (!float.TryParse(words[0], NumberStyles.Float, CultureIV, out f)) return DefaultValue;
		res.X = f;
		if (!float.TryParse(words[1], NumberStyles.Float, CultureIV, out f)) return DefaultValue;
		res.Y = f;
		if (!float.TryParse(words[2], NumberStyles.Float, CultureIV, out f)) return DefaultValue;
		res.Z = f;
		return res;
	}
    public static float StringToFloat(string Input, float DefaultValue) {
		if (((object)(Input) == null) || (Input.Length == 0)) return DefaultValue;
		float res = DefaultValue;
		if (!float.TryParse(Input, NumberStyles.Float, CultureIV, out res)) return DefaultValue;
		return res;
	}
    public static int StringToInteger(string Input, int DefaultValue) {
		if (((object)(Input) == null) || (Input.Length == 0)) return DefaultValue;
		
		if (Input.StartsWith("&H",StringComparison.InvariantCultureIgnoreCase) || Input.StartsWith("0x",StringComparison.InvariantCultureIgnoreCase)) {
			if (Input.Length < 3) return DefaultValue;
			try {
				return HexToInteger(Input.Substring(2));
			} catch {
				return DefaultValue;
			}
		}
		
		int res = DefaultValue;
		if (!int.TryParse(Input, NumberStyles.Integer, CultureIV, out res)) return DefaultValue;
		return res;
	}
    public static bool StringToBoolean(string Input, bool DefaultValue) {
		if (((object)(Input) == null) || (Input.Length == 0)) return DefaultValue;
		Input = Input.ToLower();
		if (Input == "true")  return true;
		if (Input == "false") return false;
		if (Input == "yes")   return true;
		if (Input == "no")    return false;
		if (Input == "on")    return true;
		if (Input == "off")   return false;
		if (Input == "1")     return true;
		if (Input == "0")     return false;
		return DefaultValue;
	}
    public static string FloatToString(float Input, int Digits) {
		return Input.ToString("F"+Digits.ToString(),CultureIV);
	}
    public static string FloatToString(float Input) {
		return FloatToString(Input, 2);
	}
    public static System.Byte[] FileToData(string Filename) {
		try {
			if (!System.IO.File.Exists(Filename)) return new System.Byte[0] ;
			System.IO.FileStream fs = new System.IO.FileStream(Filename, System.IO.FileMode.Open, System.IO.FileAccess.Read, System.IO.FileShare.Read);
         System.Byte[] inbytes = new System.Byte[(int)fs.Length] ;
         fs.Read(inbytes, 0, inbytes.Length);
         fs.Close();
         
         return inbytes;
		} catch {
         return new System.Byte[0] ;
		}
	}
    public static string FileToString(string Filename, System.Text.Encoding Encoding) { return Host.Read(Filename) ?? ""; }
    public static bool DataToFile(string Filename, System.Byte[] Data) {
		try {
			System.IO.FileStream fs = new System.IO.FileStream(Filename, System.IO.FileMode.Create, System.IO.FileAccess.Write);
         fs.Write(Data, 0, Data.Length);
         fs.Close();
         
         return true;
		} catch {
         return false;
		}
	}
    public static bool StringToFile(string Filename, string Data, System.Text.Encoding Encoding) { return Host.Write(Filename, Data); }
    public static float RadianToDegree(float radians) {
		return radians * (float)(180.0 / System.Math.PI);
	}
    public static float RadianToDegree(double radians) {
		return (float)(radians * (180.0 / System.Math.PI));
	}
    public static float DegreeToRadian(float degrees) {
		return degrees * (float)(System.Math.PI / 180.0);
	}
    public static GTA.Vector3 HeadingToDirection(float Heading) {
		Heading = DegreeToRadian(Heading);
		GTA.Vector3 res = new GTA.Vector3();
		res.X = (float)-Math.Sin(Heading);
		res.Y = (float)Math.Cos(Heading);
		res.Z = 0.0f;
		return res;
	}
    public static GTA.Vector3 RotationToDirection(GTA.Vector3 Rotation) {
		float rotZ = DegreeToRadian(Rotation.Z);
		float rotX = DegreeToRadian(Rotation.X);
		float multXY = System.Math.Abs((float)Math.Cos(rotX));
		GTA.Vector3 res = new GTA.Vector3();
		res.X = (float)(-Math.Sin(rotZ)) * multXY;
		res.Y = (float)(Math.Cos(rotZ)) * multXY;
		res.Z = (float)(Math.Sin(rotX));
		return res;
	}
    public static float DirectionToHeading(GTA.Vector3 dir) {
		dir.Z = 0.0f;
		dir.Normalize();
		return RadianToDegree(-System.Math.Atan2(dir.X, dir.Y));
	}
    public static GTA.Vector3 DirectionToRotation(GTA.Vector3 dir, float roll) {
		dir = Vector3.Normalize(dir);

      GTA.Vector3 rotval = new GTA.Vector3();
      
      rotval.Z = -RadianToDegree(System.Math.Atan2(dir.X, dir.Y));
      
		GTA.Vector3 rotpos = Vector3.Normalize( new Vector3(dir.Z, new Vector3(dir.X, dir.Y, 0.0f).Length() , 0.0f) );

      rotval.X = RadianToDegree(System.Math.Atan2(rotpos.X, rotpos.Y));

      rotval.Y = roll; 
      return rotval;
	}
    public static GTA.WeaponSlot GetSlotUsedByWeapon(GTA.Weapon Weapon) {
		if (Weapon <= GTA.Weapon.Unarmed) return GTA.WeaponSlot.Unarmed;
		int slot = 0;
		Scripting.GetWeaponTypeSlot((int)Weapon,out slot);
		return (GTA.WeaponSlot)slot;
	}
  }
}
namespace GTA.value {
  public partial class Euphoria {
    private Ped ped;
    private Dictionary<GTA.Euphoria.nmMessageID,GTA.Euphoria.BaseHelper> pHelperCache;
    private HelperType GetHelper<HelperType>(GTA.Euphoria.nmMessageID MessageID) where HelperType : GTA.Euphoria.BaseHelper {
		GTA.Euphoria.BaseHelper h;
		if ((object)(pHelperCache) == null) {
			pHelperCache = new Dictionary<GTA.Euphoria.nmMessageID,GTA.Euphoria.BaseHelper>();
		} else {
			if (pHelperCache.TryGetValue(MessageID, out h)) return (HelperType)h;
		}
		h = (GTA.Euphoria.BaseHelper)Activator.CreateInstance(typeof(HelperType), ped);
		pHelperCache.Add(MessageID, h);
		return (HelperType)h;
	}
    internal Euphoria(Ped ped) {
		this.ped = ped;
	}
    public GTA.Euphoria.ArmsWindmillHelper ArmsWindmill { get {
				return GetHelper<GTA.Euphoria.ArmsWindmillHelper>(GTA.Euphoria.nmMessageID.nm059_armsWindmillAdaptive);
			} }
    public GTA.Euphoria.BodyBalanceHelper BodyBalance { get {
				return GetHelper<GTA.Euphoria.BodyBalanceHelper>(GTA.Euphoria.nmMessageID.nm079_bodyBalance);
			} }
    public GTA.Euphoria.BeingShotHelper BeingShot { get {
				return GetHelper<GTA.Euphoria.BeingShotHelper>(GTA.Euphoria.nmMessageID.nm198_shot);
			} }
    public GTA.Euphoria.GrabHelper Grab { get {
				return GetHelper<GTA.Euphoria.GrabHelper>(GTA.Euphoria.nmMessageID.nm161_grab);
			} }
    public GTA.Euphoria.LeanToPositionHelper LeanToPosition { get {
				return GetHelper<GTA.Euphoria.LeanToPositionHelper>(GTA.Euphoria.nmMessageID.nm119_leanToPosition);
			} }
    public GTA.Euphoria.PedalLegsHelper PedalLegs { get {
				return GetHelper<GTA.Euphoria.PedalLegsHelper>(GTA.Euphoria.nmMessageID.nm067_pedalLegs);
			} }
  }
}
namespace GTA.Euphoria {
  public partial class General {
    private General() {}
    public static void Abort(GTA.Ped TargetPed, nmMessageID MessageID) {
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		Scripting.CreateNmMessage(false,(int)MessageID);
		Scripting.SendNmMessage(TargetPed.Handle);
	}
    public static bool GetFeedback(GTA.Ped TargetPed, nmString FeedbackID, int FeedbackNum) {
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		return Scripting.CheckNmFeedback(TargetPed.Handle,(int)FeedbackID,FeedbackNum);
	}
    internal static void EnforceRagdoll(GTA.Ped Ped, int duration) {
		if (!Ped.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SwitchPedToRagdoll(Ped.Handle, 10000, duration, 1, 1, 1, 0);  
	}
  }
  public abstract partial class BaseMessage {
    private Dictionary<int,int> ListInteger;
    private Dictionary<int,bool> ListBoolean;
    private Dictionary<int,float> ListFloat;
    private Dictionary<int,string> ListString;
    private Dictionary<int,GTA.Vector3> ListVector3;
    private Dictionary<int,int> ListHandle;
    internal nmMessageID pMessageID;
    internal void pApplyTo(GTA.Ped TargetPed) {
		if (!TargetPed.isRagdoll) General.EnforceRagdoll(TargetPed, -1); 

		Scripting.CreateNmMessage(true,(int)pMessageID);
		
		if (((object)(ListInteger) != null) && (ListInteger.Count > 0)) {
			
			foreach (KeyValuePair<int,int> item in ListInteger) {
				Scripting.SetNmMessageInt(item.Key, item.Value);
			}
		}
		if (((object)(ListBoolean) != null) && (ListBoolean.Count > 0)) {
			
			foreach (KeyValuePair<int,bool> item in ListBoolean) {
				Scripting.SetNmMessageBool(item.Key, item.Value);
			}
		}
		if (((object)(ListFloat) != null) && (ListFloat.Count > 0)) {
			
			foreach (KeyValuePair<int,float> item in ListFloat) {
				Scripting.SetNmMessageFloat(item.Key, item.Value);
			}
		}
		if (((object)(ListString) != null) && (ListString.Count > 0)) {
			
			foreach (KeyValuePair<int,string> item in ListString) {
				string ptr = (item.Value);
				Scripting.SetNmMessageString(item.Key, ptr);
				
			}
		}
		if (((object)(ListVector3) != null) && (ListVector3.Count > 0)) {
			
			foreach (KeyValuePair<int,GTA.Vector3> item in ListVector3) {
				Scripting.SetNmMessageVec3(item.Key, item.Value.X, item.Value.Y, item.Value.Z);
			}
		}
		if (((object)(ListHandle) != null) && (ListHandle.Count > 0)) {
			
			foreach (KeyValuePair<int,int> item in ListHandle) {
				Scripting.SetNmMessageInstanceIndex(item.Key, 0, item.Value, 0);
			}
		}

		
		if (!TargetPed.Exists()) { throw new NonExistingObjectException(); };
		Scripting.SendNmMessage(TargetPed.Handle);
	}
    internal void pApplyTo(GTA.Ped TargetPed, int EnforceRagdollDuration) {
		if (EnforceRagdollDuration != 0) General.EnforceRagdoll(TargetPed, EnforceRagdollDuration); 
		pApplyTo(TargetPed);
	}
    internal BaseMessage(nmMessageID MessageID) {
			pMessageID = MessageID;
			
		}
    public void SetValue(nmString ValueID, double Value) {
			if ((object)(ListFloat) == null) ListFloat = new Dictionary<int,float>();
			ListFloat[(int)ValueID] = (float)Value;
		}
    public void SetValue(nmString ValueID, GTA.@base.HandleObject Value) {
			if (!Value.Exists()) { throw new NonExistingObjectException(); };
			if ((object)(ListHandle) == null) ListHandle = new Dictionary<int,int>();
			if ((object)(Value) != null)
				ListHandle[(int)ValueID] = Value.Handle;
			else
				ListHandle[(int)ValueID] = 0;
		}
    public void SetValue(nmString ValueID, GTA.Vector3 Value) {
			if ((object)(ListVector3) == null) ListVector3 = new Dictionary<int,GTA.Vector3>();
			ListVector3[(int)ValueID] = Value;
		}
    public void SetValue(nmString ValueID, string Value) {
			if ((object)(ListString) == null) ListString = new Dictionary<int,string>();
			ListString[(int)ValueID] = Value;
		}
    public void SetValue(nmString ValueID, float Value) {
			if ((object)(ListFloat) == null) ListFloat = new Dictionary<int,float>();
			ListFloat[(int)ValueID] = Value;
		}
    public void SetValue(nmString ValueID, bool Value) {
			if ((object)(ListBoolean) == null) ListBoolean = new Dictionary<int,bool>();
			ListBoolean[(int)ValueID] = Value;
		}
    public void SetValue(nmString ValueID, int Value) {
			if ((object)(ListInteger) == null) ListInteger = new Dictionary<int,int>();
			ListInteger[(int)ValueID] = Value;
		}
  }
  public abstract partial class BaseHelper : BaseMessage {
    protected GTA.Ped pPed;
    protected bool GetFeedback(nmString FeedbackID, int FeedbackNum) {
			return General.GetFeedback(pPed,FeedbackID,FeedbackNum);
		}
    internal BaseHelper(GTA.Ped Ped, nmMessageID MessageID) : base(MessageID) {
			pPed = Ped;
		}
    internal void pStart(int Duration) {
			pApplyTo(pPed,Duration);
		}
    internal void pStart() {
			pApplyTo(pPed);
		}
    public void Stop() {
			General.Abort(pPed,pMessageID);
		}
  }
}
namespace GTA.Euphoria {
  public enum GrabMethod {
		Line,
		Surface,
	}
  public enum nmMessageID: int {
		nm000_stopAllBehaviours = 0,
		nm008_bodyRelax = 8,
		nm014_configureBalance = 14,
		nm023_defineAttachedObject = 23,
		nm028_setStiffness = 28,
		nm041_bodyWrithe = 41,
		nm059_armsWindmillAdaptive = 59,
		nm067_pedalLegs = 67,
		nm079_bodyBalance = 79,
		nm114_leanInDirection = 114,
		nm119_leanToPosition = 119,
		nm124_leanTowardsObject = 124,
		nm130_braceForImpact = 130,
		nm145_upperBodyFlinch = 145,
		nm161_grab = 161,
		nm189_catchFall = 189,
		nm198_shot = 198,
		nm234_shotRelax = 234,
		nm237_headLook = 237,
		nm246_highFall = 246,
		nm267_stayUpright = 267,
		nm270_rollDownStairs = 270,
		nm289_fallOverWall = 289,
		nm299_pointArm = 299,
	}
  public enum nmString: int {
		nm000_stopAllBehaviours, 
		nm001,
		nm002_start,
		nm003_activePose,
		nm004,
		nm005_mask,
		nm006_incomingTransforms,
		nm007,

		nm008_bodyRelax, 
		nm009,
		nm010_relaxation,
		nm011_mask,
		nm012_holdPose,
		nm013_damping,

		nm014_configureBalance, 
		nm015,
		nm016_stepHeight,
		nm017_legStiffness,
		nm018_taperKneeStrength,
		nm019_balanceAbortThreshold,
		nm020_stepClampScale,
		nm021_configureBalanceReset,
		nm022,

		nm023_defineAttachedObject, 
		nm024,
		nm025_partIndex,
		nm026_worldPos,
		nm027_objectMass,

		nm028_setStiffness, 
		nm029,
		nm030_mask,
		nm031_bodyStiffness,
		nm032_damping,
		nm033_bodyRollUp,
		nm034_Roll_Up,
		nm035_mask,
		nm036_stiffness,
		nm037_legPush,
		nm038_armReachAmount,
		nm039_useArmToSlowDown,
		nm040_asymmetricalLegs,

		nm041_bodyWrithe, 
		nm042,
		nm043_armStiffness,
		nm044_legStiffness,
		nm045_backStiffness,
		nm046_legPeriod,
		nm047_armPeriod,
		nm048_backPeriod,
		nm049_legDamping,
		nm050_armDamping,
		nm051_backDamping,
		nm052_legAmplitude,
		nm053_armAmplitude,
		nm054_backAmplitude,
		nm055_kneeAmplitude,
		nm056_elbowAmplitude,
		nm057_mask,
		nm058_rollOverFlag,

		nm059_armsWindmillAdaptive, 
		nm060,
		nm061_armStiffness,
		nm062_bodyStiffness,
		nm063_period,
		nm064_amplitude,
		nm065_phase,
		nm066_disableOnImpact, 

		nm067_pedalLegs, 
		nm068,
		nm069_backPedal,
		nm070_legStiffness,
		nm071_pedalLeftLeg,
		nm072_pedalRightLeg,
		nm073_radius,
		nm074_angularSpeed,
		nm075_pedalOffset,
		nm076_speedAsymmetry,
		nm077_adaptivePedal4Dragging,
		nm078_angSpeedMultiplier4Dragging,

		nm079_bodyBalance, 
		nm080_balance,
		nm081_bodyStiffness, 
		nm082_damping,	
		nm083_elbow, 
		nm084_shoulder, 
		nm085_maxSteps, 
		nm086_useHeadLook,
		nm087_headLookPos,
		nm088_headLookInstanceIndex,
		nm089_headLookAlwaysTimeout, 
		nm090_somersaultAngle,
		nm091_somersaultAngleThreshold, 
		nm092_sideSomersaultAngle,
		nm093_sideSomersaultAngleThreshold, 
		nm094_returningToBalanceArmsOut, 
		nm095_armsOutOnPush, 
		nm096_armsOutStraightenElbows,
		nm097_armsOutMinLean2,
		nm098_bodyTurnTimeout,		
		nm099_angVelMultiplier,
		nm100_angVelThreshold,
		nm101_armsOutOnPushMultiplier, 
		nm102_armsOutOnPushTimeout, 
		nm103_useBodyTurn,
		nm104_elbowAngleOnContact,
		nm105_bendElbowsTime,
		nm106_bendElbowsGait, 
		nm107_headLookAtVelProb,
		nm108_turnOffProb,		
		nm109_turn2VelProb,		
		nm110_turnAwayProb,		
		nm111_turnLeftProb,		
		nm112_turnRightProb,		
		nm113_turn2TargetProb,	

		nm114_leanInDirection, 
		nm115,
		nm116_dir,
		nm117_leanAmount,
		nm118_applyAsForce,

		nm119_leanToPosition, 
		nm120,
		nm121_pos,
		nm122_leanAmount,
		nm123_applyAsForce,

		nm124_leanTowardsObject, 
		nm125,
		nm126_offset,
		nm127_leanAmount,
		nm128_instanceIndex,
		nm129_applyAsForce,

		nm130_braceForImpact, 
		nm131,
		nm132_pos,
		nm133_look,
		nm134_instanceIndex,
		nm135_braceDistance,
		nm136_reachAbsorbtionTime,
		nm137_targetPredictionTime,
		nm138_bodyStiffness,
		nm139_grabDontLetGo,
		nm140_grabStrength,
		nm141_grabDistance,
		nm142_grabReachAngle,
		nm143_grabHoldTimer,
		nm144_legStiffness,

		nm145_upperBodyFlinch, 
		nm146,
		nm147_pos,
		nm148_leftHanded,
		nm149_rightHanded,
		nm150_handDistanceVertical,
		nm151_handDistanceLeftRight,
		nm152_handDistanceFrontBack,
		nm153_bodyStiffness,
		nm154_bodyDamping,
		nm155_backBendAmount,
		nm156_useLeftArm,
		nm157_useRightArm,
		nm158_noiseScale,
		nm159_newHit,
		nm160_turnTowards,

		nm161_grab, 
		nm162_RightArmGrab,
		nm163_bodyStiffness,
		nm164_grabStrength,
		nm165_pos1,
		nm166_pos2,
		nm167_pos3,
		nm168_pos4,
		nm169_normalL,
		nm170_normalR,
		nm171_linegrab,
		nm172_surfaceGrab,
		nm173_justbrace,
		nm174_tryToPullUp,
		nm175_useLeft,
		nm176_useRight,
		nm177_instanceIndex,
		nm178_dontLetGo,
		nm179_grabDist,
		nm180_reachAngle,
		nm181_oneSideReachAngle,
		nm182_pullUpStrengthLeft,
		nm183_pullUpStrengthRight,
		nm184_pullUpTime,
		nm185_grabHoldMaxTimer,
		nm186_instancePartIndex,
		nm187,
		nm188_LeftArmGrab,

		nm189_catchFall, 
		nm190_Catch_Fall_2,
		nm191_legsStiffness,
		nm192_armsStiffness,
		nm193_torsoStiffness,
		nm194_backwardsMinArmOffset,
		nm195_forwardMaxArmOffset,
		nm196_zAxisSpinReduction,
		nm197_useHeadLook,

		nm198_shot, 
		nm199_Shot,
		nm200_bodyStiffness,
		nm201_bodyPart,
		nm202_crouching,
		nm203_reachForWound, 
		nm204_fling,
		nm205_chickenArms,
		nm206_grabHoldTime,
		nm207_maxSteps,
		nm208_loosenessAmount,
		nm209_stableHandsAndNeck,
		nm210_useHeadLook,
		nm211_hitPoint,
		nm212_bulletVel,
		nm213_normal,
		nm214_headLook,
		nm215_timeBeforeReachForWound, 
		nm216_timeBeforeCollapseWoundLeg, 
		nm217_spinePainTime,
		nm218_spinePainMultiplier,
		nm219_spinePainTwistMultiplier,
		nm220_useCatchFallOnFall,
		nm221_headLookAtWoundMinTimer,
		nm222_headLookAtWoundMaxTimer,
		nm223_headLookAtHeadPosMinTimer,
		nm224_headLookAtHeadPosMaxTimer,
		nm225_melee,
		nm226_addShockSpin,
		nm227_randomizeShockSpinDirection,
		nm228_alwaysAddShockSpin,
		nm229_shockSpinMin,
		nm230_shockSpinMax,
		nm231_shockSpinLiftForceMult,
		nm232_shockSpinDecayMult,
		nm233_shockSpinScalePerComponent,

		nm234_shotRelax, 
		nm235,
		nm236_relaxPeriod,

		nm237_headLook, 
		nm238,
		nm239_damping,
		nm240_stiffness,
		nm241_instanceIndex,
		nm242_vel,
		nm243_pos,
		nm244_alwaysLook,
		nm245_alwaysEyesHorizontal,

		nm246_highFall,
		nm247_HighFall,
		nm248_bodyStiffness,
		nm249_bodydamping,
		nm250_pdStrength,
		nm251_crashOrLandCutOff,
		nm252_landCutOffVelocity,
		nm253_catchfalltime,
		nm254_armsUp,
		nm255_legRadius,
		nm256_legAngSpeed,
		nm257_armPeriod,
		nm258_armAmplitude,
		nm259_fowardRoll,
		nm260_aimAngleBase,
		nm261_sideD,
		nm262_fowardOffsetOfLegIK,
		nm263_fowardVelRotation,
		nm264_orientateBodyToFallDirection,
		nm265_useZeroPose,
		nm266_ignorWorldCollisions,

		nm267_stayUpright, 
		nm268,
		nm269_stiffness,

		nm270_rollDownStairs, 
		nm271,
		nm272_stiffness,
		nm273_damping,
		nm274_forcemag,
		nm275_asymmetry,
		nm276_m_useArmToSlowDown,
		nm277_useZeroPose,
		nm278_spinWhenInAir,
		nm279_m_legPush,
		nm280_armReachLength,
		nm281_m_armReachAmount,
		nm282_tryToAvoidHeadbuttingGround,
		nm283_useCustomRollDir,
		nm284_customRollDir,
		nm285_stiffnessDecayTime,
		nm286_stiffnessDecayTarget,
		nm287_asymmetricalLegs,
		nm288_zAxisSpinReduction,

		nm289_fallOverWall, 
		nm290,
		nm291_bodyStiffness,
		nm292_damping,
		nm293_magOfForce,
		nm294_maxDistanceFromPelToHitPoint,
		nm295_useSpecifiedPoint,
		nm296_fallOverPoint,
		nm297_fallOverEdge,
		nm298_bodyTwist,

		nm299_pointArm, 
		nm300,
		nm301_target,
		nm302_twist,
		nm303_armStraightness,
		nm304_useLeftArm,
		nm305_armStiffness,
		nm306_armDamping,
		nm307_instanceIndex,
		nm308_pointSwingLimit,
		nm309_useZeroPoseWhenNotPointing,
	}
}
namespace GTA.Euphoria {
  public partial class CustomMessage : BaseMessage {
    public CustomMessage(nmMessageID MessageID) : base(MessageID) {
		}
    public nmMessageID MessageID { get {
				return pMessageID;
			} }
    public void SendTo(GTA.Ped TargetPed, int Duration) {
			pApplyTo(TargetPed,Duration);
		}
    public void SendTo(GTA.Ped TargetPed) {
			pApplyTo(TargetPed);
		}
    public void Abort(GTA.Ped TargetPed) {
			General.Abort(TargetPed,pMessageID);
		}
  }
  public partial class CustomHelper : BaseHelper {
    public CustomHelper(GTA.Ped Ped, nmMessageID MessageID) : base(Ped, MessageID) {
		}
    public void Start(int Duration) {
			pStart(Duration);
		}
    public void Start() {
			pStart();
		}
  }
}
namespace GTA.Euphoria {
  public partial class ArmsWindmillHelper : CustomHelper {
    public ArmsWindmillHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm059_armsWindmillAdaptive) {
		}
    public bool DisableOnImpact { set {
				SetValue(nmString.nm066_disableOnImpact,value);
			} }
  }
}
namespace GTA.Euphoria {
  public partial class BeingShotHelper : CustomHelper {
    public BeingShotHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm198_shot) {
		}
    public bool ReachForWound { set {
				SetValue(nmString.nm203_reachForWound,value);
			} }
    public float TimeBeforeReachForWound { set {
				SetValue(nmString.nm215_timeBeforeReachForWound,value);
			} }
    public float TimeBeforeCollapse { set {
				SetValue(nmString.nm216_timeBeforeCollapseWoundLeg,value);
			} }
  }
}
namespace GTA.Euphoria {
  public partial class BodyBalanceHelper : CustomHelper {
    public BodyBalanceHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm079_bodyBalance) {
		}
    public bool isBalanced { get {
				return !GetFeedback(nmString.nm080_balance,1);
			} }
    public float Stiffness { set {
				SetValue(nmString.nm081_bodyStiffness,value);
			} }
    public float Damping { set {
				SetValue(nmString.nm082_damping,value);
			} }
    public int MaxSteps { set {
				SetValue(nmString.nm085_maxSteps,value);
			} }
  }
}
namespace GTA.Euphoria {
  public partial class GrabHelper : CustomHelper {
    public GrabHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm161_grab) {
		}
    public bool isLeftHandGrabbed { get {
				return GetFeedback(nmString.nm188_LeftArmGrab,0);
			} }
    public bool isRightHandGrabbed { get {
				return GetFeedback(nmString.nm162_RightArmGrab,0);
			} }
    public bool isGrabbed { get {
				return (isLeftHandGrabbed || isRightHandGrabbed);
			} }
    public float GrabStrength { set {
				SetValue(nmString.nm164_grabStrength,value);
			} }
    public float GrabDistance { set {
				SetValue(nmString.nm179_grabDist,value);
			} }
    public Euphoria.GrabMethod GrabMethod { set {
				switch (value) {
					case Euphoria.GrabMethod.Line:
						SetValue(nmString.nm172_surfaceGrab,false);
						SetValue(nmString.nm171_linegrab,true);
						break;
					case Euphoria.GrabMethod.Surface:
						SetValue(nmString.nm171_linegrab,false);
						SetValue(nmString.nm172_surfaceGrab,true);
						break;
					default:
						SetValue(nmString.nm171_linegrab,false);
						SetValue(nmString.nm172_surfaceGrab,false);
						break;
				}
			} }
    public bool UseLeftHand { set {
				SetValue(nmString.nm175_useLeft,value);
			} }
    public bool UseRightHand { set {
				SetValue(nmString.nm176_useRight,value);
			} }
    public bool DontLetGo { set {
				SetValue(nmString.nm178_dontLetGo,value);
			} }
    public @base.HandleObject ItemToGrab { set {
				SetValue(nmString.nm177_instanceIndex,value);
			} }
    public int MaxDuration { set {
				SetValue(nmString.nm185_grabHoldMaxTimer,value);
			} }
    public Vector3 Offset1 { set {
				SetValue(nmString.nm165_pos1,value);
			} }
    public Vector3 Offset2 { set {
				SetValue(nmString.nm166_pos2,value);
			} }
    public Vector3 Offset3 { set {
				SetValue(nmString.nm167_pos3,value);
			} }
    public Vector3 Offset4 { set {
				SetValue(nmString.nm168_pos4,value);
			} }
  }
}
namespace GTA.Euphoria {
  public partial class LeanToPositionHelper : CustomHelper {
    public LeanToPositionHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm119_leanToPosition) {
		}
    public Vector3 Position { set {
				SetValue(nmString.nm121_pos,value);
			} }
    public float Amount { set {
				SetValue(nmString.nm122_leanAmount,value);
			} }
    public bool ApplyAsForce { set {
				SetValue(nmString.nm123_applyAsForce,value);
			} }
  }
}
namespace GTA.Euphoria {
  internal partial class LeanTowardsObjectHelper : CustomHelper {
    public LeanTowardsObjectHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm124_leanTowardsObject) {
		}
    public Vector3 Offset { set {
				SetValue(nmString.nm126_offset,value);
			} }
    public float Amount { set {
				SetValue(nmString.nm127_leanAmount,value);
			} }
    public bool ApplyAsForce { set {
				SetValue(nmString.nm129_applyAsForce,value);
			} }
    public @base.HandleObject ObjectToLeanTo { set {
				SetValue(nmString.nm128_instanceIndex,value);
			} }
  }
}
namespace GTA.Euphoria {
  public partial class PedalLegsHelper : CustomHelper {
    public PedalLegsHelper(GTA.Ped Ped) : base(Ped, nmMessageID.nm067_pedalLegs) {
		}
    public bool UseLeftLeg { set {
				SetValue(nmString.nm071_pedalLeftLeg,value);
			} }
    public bool UseRightLeg { set {
				SetValue(nmString.nm072_pedalRightLeg,value);
			} }
  }
}