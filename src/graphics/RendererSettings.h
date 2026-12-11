#pragma once
#include "gui/interface/Point.h"
#include "simulation/ElementGraphics.h"
#include "simulation/ElementDefs.h"
#include "FindingElement.h"
#include <cstdint>
#include <optional>
#include <variant>

struct HdispLimitExplicit
{
	float value;
};
struct HdispLimitAuto
{
};
using HdispLimit = std::variant<
	HdispLimitExplicit,
	HdispLimitAuto
>;

struct RendererSettings
{
	uint32_t renderMode = RENDER_BASC | RENDER_FIRE | RENDER_SPRK | RENDER_EFFE;
	uint32_t displayMode = 0;
	uint32_t colorMode = COLOUR_DEFAULT;
	std::optional<FindingElement> findingElement;
	bool gravityZonesEnabled = false;
	bool gravityFieldEnabled = false;
	enum DecorationLevel
	{
		decorationDisabled,
		decorationEnabled,
		decorationAntiClickbait,
	};
	DecorationLevel decorationLevel = decorationEnabled;
	bool debugLines = false;
	// Realistic rendering pass (fire glow falloff, lava glow vs temperature,
	// smoke fade, liquid surface/depth shading — see RealisticVisuals.h).
	// Default ON; set to false to restore the original v100.1 look. There
	// is no GUI checkbox for this (RenderView is outside this pass's scope);
	// GameModel / presets leave it at the default.
	bool realisticVisuals = true;
	// Heat shimmer gate (RealisticVisuals.h). Wired in v0.5:
	// Renderer::render_heatshimmer() resamples the retained frame
	// above hot cells when this is true. Default OFF (cost + visual
	// change); set true for the realistic look. GUI checkbox in
	// RenderView (v0.6, below DISPLAY_PERS) and Lua ren.heatShimmer().
	bool heatShimmer = false;
	ui::Point mousePos = { 0, 0 };
	int gridSize = 0;
	bool gridCheckerboard = false;
	float fireIntensity = 1;
	HdispLimit wantHdispLimitMin = HdispLimitExplicit{ MIN_TEMP };
	HdispLimit wantHdispLimitMax = HdispLimitExplicit{ MAX_TEMP };
	Rect<int> autoHdispLimitArea = RES.OriginRect();
};
