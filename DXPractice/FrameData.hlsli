#ifndef FRAME_DATA_HLSLI
#define FRAME_DATA_HLSLI

static const int maxFloorMarks = 8; // = FrameData.h
static const int floorMarkRing = 0; // = FloorMarkType
static const int floorMarkRipple = 1;
static const int floorMarkScorch = 2;

// = FloorMarkData: 3 rows of 16 bytes
struct FloorMark
{
	float2 centerXZ;
	float elapsedSec; // < 0 = free slot
	float durationSec;
	float3 color;
	float radius;
	int type;
	float width;
	float intensity;
	float floorMarkPadding0;
};

cbuffer FrameCBuf : register(b4)
{
	float time;
	float fogStart;
	float fogEnd;
	float framePadding0;
	float3 fogColor;
	float framePadding1;
	FloorMark floorMarks[maxFloorMarks];
}

#endif
