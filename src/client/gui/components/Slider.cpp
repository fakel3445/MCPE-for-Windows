#include "Slider.h"
#include "../../Minecraft.h"
#include "../Font.h"
#include "../../renderer/Textures.h"
#include "../Screen.h"
#include "../Ui072.h"
#include "../../../util/Mth.h"
#include <algorithm>
#include <assert.h>
Slider::Slider(Minecraft* minecraft, const Options::Option* option,  float progressMin, float progressMax)
: sliderType(SliderProgress), mouseDownOnElement(false), option(option), numSteps(0), progressMin(progressMin), progressMax(progressMax) {
	if(option != NULL) {
		percentage = (minecraft->options.getProgressValue(option) - progressMin) / (progressMax - progressMin);
	}
}

Slider::Slider(Minecraft* minecraft, const Options::Option* option, const std::vector<int>& stepVec )
: sliderType(SliderStep),
  curStepValue(0),
  curStep(0),
  sliderSteps(stepVec),
  mouseDownOnElement(false),
  option(option),
  percentage(0),
  progressMin(0.0f),
  progressMax(1.0) {
	assert(stepVec.size() > 1);
	numSteps = sliderSteps.size();
	if(option != NULL) {
		curStepValue = minecraft->options.getIntValue(option);
		std::vector<int>::iterator currentItem = std::find(sliderSteps.begin(), sliderSteps.end(), curStepValue);
		if(currentItem != sliderSteps.end()) {
			curStep = (int)(currentItem - sliderSteps.begin());
			percentage = float(curStep) / (numSteps - 1);
		}
	}
}

// Look of the 0.7.x settings: thin grey line, beige handle. Step sliders show the name of the
// current step to the right of the line.
void Slider::render( Minecraft* minecraft, int xm, int ym ) {
	const int tw = trackWidth();
	const bool hover = mouseDownOnElement || (pointInside(xm, ym) && xm < x + tw);
	Ui072::g().slider(x, y, tw, height, percentage, sliderType == SliderStep ? numSteps : 0, hover);

	if (sliderType == SliderStep && !stepLabels.empty() && numSteps > 1) {
		int s = (int)(percentage * (numSteps - 1) + 0.5f);
		if (s < 0) s = 0;
		if (s >= (int)stepLabels.size()) s = (int)stepLabels.size() - 1;
		const int zoneW = width - tw - 6;
		Ui072::g().textPlain(minecraft, Ui072::fit(minecraft, stepLabels[s], zoneW, 1.0f), x + tw + 6, y + height / 2, 0xffc9bfba, 1.0f);
	}
}

void Slider::mouseClicked( Minecraft* minecraft, int x, int y, int buttonNum ) {
	if(pointInside(x, y) && x < this->x + trackWidth()) {
		mouseDownOnElement = true;
		updateFromMouse(minecraft, x);
	}
}

void Slider::mouseReleased( Minecraft* minecraft, int x, int y, int buttonNum ) {
	mouseDownOnElement = false;
	if(sliderType == SliderStep) {
		curStep = Mth::floor((percentage * (numSteps-1) + 0.5f));
		curStepValue = sliderSteps[Mth::Min(curStep, numSteps-1)];
		percentage = float(curStep) / (numSteps - 1);
		setOption(minecraft);
	}
}

void Slider::tick(Minecraft* minecraft) {
	if(minecraft->screen != NULL) {
		int xm = Mouse::getX();
		int ym = Mouse::getY();
		minecraft->screen->toGUICoordinate(xm, ym);
		if(mouseDownOnElement) {
			updateFromMouse(minecraft, xm);
		}
	}
}

void Slider::updateFromMouse( Minecraft* minecraft, int xm ) {
	const int kw = 8;
	const int travel = trackWidth() - kw;
	if (travel <= 0) return;
	percentage = Mth::clamp(float(xm - (x + kw / 2)) / float(travel), 0.0f, 1.0f);
	if (sliderType == SliderStep && numSteps > 1) {
		// the knob follows the mouse, the value snaps to the closest step on release
		return;
	}
	setOption(minecraft);
}

void Slider::setOption( Minecraft* minecraft ) {
	if(option != NULL) {
		if(sliderType == SliderStep) {
			if(minecraft->options.getIntValue(option) != curStepValue) {
				minecraft->options.set(option, curStepValue);
			}
		} else {
			if(minecraft->options.getProgressValue(option) != percentage * (progressMax - progressMin) + progressMin) {
				minecraft->options.set(option, percentage *  (progressMax - progressMin) + progressMin);
			}
		}
	}
}
