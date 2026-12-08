// Arena floor: unlit, world-space grid (grid / pulses / fog come in later steps)

// only camPos is used here: layout must match PixelShader.hlsl up to camPos
cbuffer LightCBuf : register(b0)
{
	float3 lightPos;
	float padding0;
	float3 ambient;
	float padding1;
	float3 diffuseColor;
	float diffuseIntensity;
	float attConst;
	float attLin;
	float attQuad;
	float padding2;
	float3 camPos;
	float padding4;
}

#include "FrameData.hlsli"

// floor look, filled by RenderSystem from GridFloorComponent (GridFloorData.h): every field, same order
cbuffer GridFloorCBuf : register(b5)
{
	float3 floorColor;
	float minorCellSize;
	float3 lineColor;
	float majorCellSize;
	float minorLineWidth;
	float majorLineWidth;
	float minorIntensity;
	float majorIntensity;
	float pulseSpeed;
	float pulseLength;
	float pulseDensity;
	float pulseIntensity;
	float ringPeriod;
	float ringSpeed;
	float ringWidth;
	float ringIntensity;
	float glowWidth;
	float glowIntensity;
	float boundaryRadius;
	float boundaryWidth;
	float2 arenaCenterXZ;
	float boundaryIntensity;
	float pulseSpacing;
}

static const float pulseHeadSoftness = 0.25f; // m, softens the front edge of a pulse
static const float3 ceilingTint = float3(0.45f, 0.45f, 0.47f); //TODO: temp maybe? ceiling color

struct GridSample
{
	float2 coverage;
	float2 distToLine;
	float2 pixelSize;
};

GridSample SampleGrid(float2 posXZ, float cellSize, float lineWidth)
{
	GridSample result;

	result.pixelSize = float2(length(float2(ddx(posXZ.x), ddy(posXZ.x))),
	                          length(float2(ddx(posXZ.y), ddy(posXZ.y))));
	result.pixelSize = max(result.pixelSize, 1e-6f);

	// distance to the nearest line, in metres: 0 on a line, cellSize / 2 mid-cell
	result.distToLine = abs(frac(posXZ / cellSize + 0.5f) - 0.5f) * cellSize;

	// never thinner than a pixel, but dimmed by how much thinner it really is
	float2 drawWidth = max(lineWidth, result.pixelSize);
	float2 widthFade = lineWidth / drawWidth;

	// 1 inside the line, 0 outside, 1-pixel soft edge
	float2 coverage = saturate((drawWidth * 0.5f - result.distToLine) / result.pixelSize + 0.5f) * widthFade;

	// several cells per pixel -> moire: fade to the average coverage instead
	float2 tooDense = saturate(result.pixelSize / cellSize * 2.f - 1.f);
	result.coverage = lerp(coverage, lineWidth / cellSize, tooDense);

	return result;
}

float Hash(int value, uint salt)
{
	uint h = asuint(value) * 747796405u + salt * 2891336453u;
	h = ((h >> ((h >> 28u) + 4u)) ^ h) * 277803737u;
	h = (h >> 22u) ^ h;
	return float(h) / 4294967295.f;
}

// exp falloff around a line, widened to at least one pixel and dimmed by the same factor (drawWidth trick)
float Halo(float distToLine, float pixelSize)
{
	float width = max(glowWidth, pixelSize);
	return exp(-distToLine / width) * (glowWidth / width);
}

// 0..1 brightness of the running pulse on one line; family = 0 / 1 keeps the two line directions unrelated
float Pulse(int lineIndex, uint family, float along)
{
	uint salt = family * 3u;
	float isActive = step(Hash(lineIndex, salt), pulseDensity); // ~density of the lines have pulses
	float offset = Hash(lineIndex, salt + 1u); // own head start, so lines don't sync
	float direction = Hash(lineIndex, salt + 2u) < 0.5f ? -1.f : 1.f;

	// pattern slides forward at pulseSpeed, repeats every pulseSpacing metres
	float s = along * direction - pulseSpeed * time + offset * pulseSpacing;
	float u = frac(s / pulseSpacing) * pulseSpacing; // 0 = tail end, pulseLength = head

	float tail = u / pulseLength; // 0 at the tail end, 1 at the head
	float head = saturate((pulseLength - u) / pulseHeadSoftness); // soft front edge, 0 past the head
	return isActive * tail * tail * head;
}

// soft band around a ring, at least one pixel wide (dimmed to match)
float RingBand(float distFromRing, float width, float pixelSize)
{
	float drawWidth = max(width, pixelSize);
	return saturate(1.f - distFromRing / drawWidth) * (width / drawWidth);
}

// expanding ring from a centre, every period seconds; fades as it grows so the restart isn't visible
float Ring(float2 posXZ, float2 centerXZ, float elapsed, float pixelSize)
{
	float life = frac(elapsed / ringPeriod);
	float radius = life * ringPeriod * ringSpeed;
	float distFromRing = abs(length(posXZ - centerXZ) - radius);

	return RingBand(distFromRing, ringWidth, pixelSize) * (1.f - life);
}

// one-shot ring mark: grows fast then slows (ease-out, like a shockwave), fades as it goes
float FloorMarkRing(float2 posXZ, FloorMark mark, float pixelSize)
{
	float life = saturate(mark.elapsedSec / mark.durationSec);
	float grow = 1.f - (1.f - life) * (1.f - life);
	float distFromRing = abs(length(posXZ - mark.centerXZ) - mark.radius * grow);
	float fade = (1.f - life) * (1.f - life);
	return RingBand(distFromRing, mark.width, pixelSize) * fade;
}

// anti-aliased band of a given width around distance 0 (same formula as the grid lines, any shape)
float Band(float dist, float width, float pixelSize)
{
	float drawWidth = max(width, pixelSize);
	return saturate((drawWidth * 0.5f - dist) / pixelSize + 0.5f) * (width / drawWidth);
}

// glowing ring at boundaryRadius: the real movement limit (LocomotionComponent clamp)
float Boundary(float2 posXZ)
{
	float radius = length(posXZ - arenaCenterXZ);
	float distToRing = abs(radius - boundaryRadius);

	// metres per pixel ACROSS the ring: the derivative of the radius itself
	float pixelSize = max(length(float2(ddx(radius), ddy(radius))), 1e-6f);

	return Band(distToRing, boundaryWidth, pixelSize) + Halo(distToRing, pixelSize);
}

float4 main(
	float3 worldPos : POSITION,
	float3 normal : NORMAL,
	float2 texcoord : TEXCOORD
) : SV_TARGET
{
	float2 posXZ = worldPos.xz;
	float isFloor = step(0.f, normal.y);

	// two grid levels
	GridSample minor = SampleGrid(posXZ, minorCellSize, minorLineWidth);
	GridSample major = SampleGrid(posXZ, majorCellSize, majorLineWidth);
	float minorLine = max(minor.coverage.x, minor.coverage.y);
	float majorLine = max(major.coverage.x, major.coverage.y);
	float lineAmount = max(minorLine * 0, majorLine * majorIntensity);

	// halo around major lines
	float2 halo = float2(Halo(major.distToLine.x, major.pixelSize.x), Halo(major.distToLine.y, major.pixelSize.y));
	float glow = max(halo.x, halo.y) * glowIntensity;

	// running pulses: lines at constant x run along z, lines at constant z run along x
	int2 lineIndex = int2(round(posXZ / majorCellSize));
	float pulseX = Pulse(lineIndex.x, 0u, posXZ.y) * (major.coverage.x + halo.x);
	float pulseZ = Pulse(lineIndex.y, 1u, posXZ.x) * (major.coverage.y + halo.y);
	float pulse = max(pulseX, pulseZ) * pulseIntensity;

	// ring wave from the arena centre: lights the lines it passes, plus a faint fill
	float pixelSizeMinor = max(minor.pixelSize.x, minor.pixelSize.y);
	float ring = Ring(posXZ, arenaCenterXZ, time, pixelSizeMinor);
	float ringLight = ring * ringIntensity * (0.15f + max(minorLine, majorLine));

	// boundary ring: where movement stops
	float boundary = Boundary(posXZ) * boundaryIntensity;

	// floor marks (roar ring, ...): own colour, light the lines they pass plus a fill
	float3 markLight = 0.f;
	for (int i = 0; i < maxFloorMarks; i++)
	{
		FloorMark mark = floorMarks[i];
		if (mark.elapsedSec < 0.f)
		{
			continue;
		}
		if (mark.type == floorMarkRing)
		{
			markLight += mark.color * FloorMarkRing(posXZ, mark, pixelSizeMinor) * mark.intensity;
		}
	}
	markLight *= 0.35f + max(minorLine, majorLine) * isFloor;

	// emissive: everything adds on top of the dark floor
	float3 color = floorColor + lineColor * (lineAmount + glow + pulse + ringLight + boundary) + markLight;
	color *= lerp(ceilingTint, 1.f, isFloor);

	// distance fog: 0 before fogStart, 1 at fogEnd, S-curve in between
	float dist = distance(camPos, worldPos);
	float fogAmount = smoothstep(fogStart, fogEnd, dist);
	color = lerp(color, fogColor, fogAmount);

	return float4(color, 1.f);
}
