#pragma once
#include "gui/interface/Window.h"
#include "gui/interface/Fade.h"
#include <cstdint>
#include <vector>

class ModeCheckbox;

namespace ui
{
class Checkbox;
}

class Renderer;
struct RendererSettings;
class Simulation;
class RenderController;
class RenderModel;
class RenderView: public ui::Window {
	RenderController * c;
	Renderer * ren;
	RendererSettings *rendererSettings = nullptr;
	Simulation *sim = nullptr;
	std::vector<ModeCheckbox *> renderModes;
	std::vector<ModeCheckbox *> displayModes;
	std::vector<ModeCheckbox *> colourModes;
	// Heat shimmer toggle (v0.6): a plain ui::Checkbox, not a
	// ModeCheckbox — it is a boolean setting, not a bitmask mode.
	// Placed at (269, YRES+22), the free slot in the second row of
	// the display-mode group (DISPLAY_PERS sits above it at
	// (269, YRES+4)); IconBlur is the closest available icon (haze /
	// distortion) and the tooltip is the label, as for every other
	// checkbox in this panel (all icon-only, tooltip-labelled — there
	// is no room for a text label in the 40 px render strip).
	ui::Checkbox *heatShimmerCheckbox = nullptr;
	String toolTip;
	ui::Fade toolTipPresence{ ui::Fade::LinearProfile{ 120.f, 60.f }, 0, 0 };
	bool isToolTipFadingIn;
	int line1, line2, line3, line4;
	uint32_t CalculateRenderMode();
public:
	RenderView();
	void NotifyRendererChanged(RenderModel * sender);
	void NotifySimulationChanged(RenderModel * sender);
	void NotifyRenderChanged(RenderModel * sender);
	void NotifyDisplayChanged(RenderModel * sender);
	void NotifyColourChanged(RenderModel * sender);
	void NotifyHeatShimmerChanged(RenderModel * sender);
	void AttachController(RenderController * c_) { c = c_; }
	void OnMouseDown(int x, int y, unsigned button) override;
	void OnTryExit(ExitMethod method) override;
	void OnDraw() override;
	void OnTick() override;
	void OnKeyPress(int key, int scan, bool repeat, bool shift, bool ctrl, bool alt) override;
	void ToolTip(ui::Point senderPosition, String toolTip) override;
	virtual ~RenderView();
};
