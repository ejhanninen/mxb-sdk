/* piboso.h - data MX Bikes sends to plugins (interface 9, data version 8).
 *
 * Field layout from PiBoSo's official example, mxb_example.c, plus the fields
 * the current game also sends (marked "added"). Sizes checked against
 * beta21g: SPluginsBikeEvent_t is 820 bytes, SPluginsBikeData_t is 192.
 * X+ is right, Y+ is up, Z+ is forward.
 */
#ifndef MX_PIBOSO_H
#define MX_PIBOSO_H

typedef struct {
    char m_szRiderName[100];
    char m_szBikeID[100];
    char m_szBikeName[100];
    int m_iNumberOfGears;
    int m_iMaxRPM;
    int m_iLimiter;
    int m_iShiftRPM;
    float m_fEngineOptTemperature;       /* Celsius */
    float m_afEngineTemperatureAlarm[2]; /* Celsius, low and high */
    float m_fMaxFuel;                    /* litres */
    float m_afSuspMaxTravel[2];          /* metres, front and rear */
    float m_fSteerLock;                  /* degrees */
    char m_szCategory[100];
    char m_szTrackID[100];
    char m_szTrackName[100];
    float m_fTrackLength;                /* metres */
    int m_iType;                         /* 1 testing, 2 race, 4 straight rhythm */
    char m_szServerName[64];             /* added; empty when offline */
    int m_iServerType;                   /* added; 0 when offline */
    char m_szGUID[100];                  /* added; personal: never log or send it */
} SPluginsBikeEvent_t;

typedef struct {
    int m_iSession;
    int m_iConditions;        /* 0 sunny, 1 cloudy, 2 rainy */
    float m_fAirTemperature;  /* Celsius */
    char m_szSetupFileName[100];
} SPluginsBikeSession_t;

typedef struct {
    int m_iRPM;
    float m_fEngineTemperature, m_fWaterTemperature; /* Celsius */
    int m_iGear;              /* 0 = neutral */
    float m_fFuel;            /* litres */
    float m_fSpeedometer;     /* m/s */
    float m_fPosX, m_fPosY, m_fPosZ;
    float m_fVelocityX, m_fVelocityY, m_fVelocityZ;
    float m_fAccelerationX, m_fAccelerationY, m_fAccelerationZ; /* G, bike space */
    float m_aafRot[3][3];
    float m_fYaw, m_fPitch, m_fRoll;                         /* degrees */
    float m_fYawVelocity, m_fPitchVelocity, m_fRollVelocity; /* degrees/s */
    float m_afSuspLength[2];
    float m_afSuspVelocity[2];
    int m_iCrashed;           /* 1 = rider is off the bike */
    float m_fSteer;           /* degrees, negative = right */
    float m_fThrottle, m_fFrontBrake, m_fRearBrake; /* 0..1 */
    float m_fClutch;          /* 0..1, 0 = fully engaged */
    float m_afWheelSpeed[2];  /* m/s */
    int m_aiWheelMaterial[2]; /* 0 = in the air */
    float m_afBrakePressure[2]; /* kPa */
    float m_fSteerTorque;     /* Nm */
    int m_iRiderStanding;     /* added */
} SPluginsBikeData_t;

typedef struct {
    int m_iLapNum, m_iInvalid;
    int m_iLapTime;           /* ms */
    int m_iBest;
} SPluginsBikeLap_t;

typedef struct {
    int m_iSplit;
    int m_iSplitTime, m_iBestDiff; /* ms */
} SPluginsBikeSplit_t;

typedef struct {
    int m_iRaceNum;
    char m_szName[100];
    char m_szBikeName[100];
    char m_szBikeShortName[100];
    char m_szCategory[100];
    int m_iUnactive;          /* 1 = has left; fields below are not set */
    int m_iNumberOfGears;
    int m_iMaxRPM;
} SPluginsRaceAddEntry_t;

typedef struct { int m_iRaceNum; } SPluginsRaceRemoveEntry_t;

/* A piece of the centreline. Angles: 0 is north. */
typedef struct {
    int m_iType;              /* 0 straight, 1 curve */
    float m_fLength;          /* metres */
    float m_fRadius;          /* metres; negative = left, 0 = straight */
    float m_fAngle;           /* degrees, at the start */
    float m_afStart[2];       /* x, z */
    float m_fHeight;          /* at the start */
} SPluginsTrackSegment_t;

typedef struct {
    int m_iType;              /* 1 testing, 2 race, 4 straight rhythm, -1 replay */
    char m_szName[100];
    char m_szTrackName[100];
    float m_fTrackLength;     /* metres */
} SPluginsRaceEvent_t;

/* Session, when racing: 0 waiting, 1 practice, 2 pre-qualify, 3 qualify practice, 4 qualify,
 * 5 warmup, 6 race 1, 7 race 2. When testing: 0 waiting, 1 in progress.
 * State: 16 in progress, 32 completed, 64 sighting lap, 256 pre-start, 512 race over, 2048 cancelled. */
typedef struct {
    int m_iSession, m_iSessionState;
    int m_iSessionLength;     /* ms, 0 = no limit */
    int m_iSessionNumLaps;
    int m_iConditions;        /* 0 sunny, 1 cloudy, 2 rainy */
    float m_fAirTemperature;  /* Celsius */
} SPluginsRaceSession_t;

typedef struct { int m_iSession, m_iSessionState, m_iSessionLength; } SPluginsRaceSessionState_t;

typedef struct {
    int m_iSession, m_iRaceNum, m_iLapNum, m_iInvalid;
    int m_iLapTime;           /* ms */
    int m_aiSplit[2];         /* ms */
    int m_iBest;              /* 1 personal best, 2 best of all */
} SPluginsRaceLap_t;

typedef struct { int m_iSession, m_iRaceNum, m_iLapNum, m_iSplit, m_iSplitTime; } SPluginsRaceSplit_t;
typedef struct { int m_iSession, m_iRaceNum, m_iTime; } SPluginsRaceHoleshot_t;

typedef struct {
    int m_iSession, m_iRaceNum;
    int m_iCommunication;     /* 1 change of state, 2 penalty */
    int m_iState;             /* 1 did not start, 3 retired, 4 disqualified */
    int m_iReason;            /* of a disqualification: 0 jump start, 1 too many offences, 2 director */
    int m_iOffence;           /* 1 jump start, 2 cutting */
    int m_iLap, m_iStart, m_iType;
    int m_iTime;              /* the penalty. PiBoSo's header says ms; others report seconds */
} SPluginsRaceCommunication_t;

typedef struct {
    int m_iSession, m_iSessionState;
    int m_iSessionTime;       /* ms */
    int m_iNumEntries;
} SPluginsRaceClassification_t;

typedef struct {
    int m_iRaceNum;
    int m_iState;             /* 1 did not start, 3 retired, 4 disqualified */
    int m_iBestLap;           /* ms */
    int m_iBestLapNum, m_iNumLaps;
    int m_iGap;               /* ms */
    int m_iGapLaps;
    int m_iPenalty;           /* ms */
    int m_iPit;               /* 1 in the pits */
} SPluginsRaceClassificationEntry_t;

typedef struct {
    int m_iRaceNum;
    float m_fPosX, m_fPosY, m_fPosZ;
    float m_fYaw;             /* degrees from north */
    float m_fTrackPos;        /* 0..1 along the centreline */
    int m_iCrashed;
} SPluginsRaceTrackPosition_t;

typedef struct {
    int m_iRaceNum;
    int m_iActive;            /* 0: the fields below are not set */
    int m_iRPM, m_iGear;
    float m_fSpeedometer;     /* m/s */
    float m_fThrottle, m_fFrontBrake; /* 0..1 */
    float m_fLean;            /* degrees, negative = left */
} SPluginsRaceVehicleData_t;

typedef struct {
    int m_iRaceNum;
    char m_szName[100];
} SPluginsSpectateVehicle_t;

#ifdef __cplusplus
static_assert(sizeof(SPluginsBikeEvent_t) == 820, "event layout");
static_assert(sizeof(SPluginsBikeData_t) == 192, "telemetry layout");
/* The sizes beta21g itself passes. */
static_assert(sizeof(SPluginsRaceEvent_t) == 0xd0 && sizeof(SPluginsRaceAddEntry_t) == 0x1a0 && sizeof(SPluginsRaceSession_t) == 0x18 &&
              sizeof(SPluginsRaceSessionState_t) == 0xc && sizeof(SPluginsRaceLap_t) == 0x20 && sizeof(SPluginsRaceSplit_t) == 0x14 &&
              sizeof(SPluginsRaceHoleshot_t) == 0xc && sizeof(SPluginsRaceCommunication_t) == 0x28 && sizeof(SPluginsRaceClassification_t) == 0x10 &&
              sizeof(SPluginsRaceTrackPosition_t) == 0x1c && sizeof(SPluginsRaceVehicleData_t) == 0x20, "race layout");
#endif
#endif
