#include "radarZoomSlider.h"
#include <i18n.h>

#include "gui/gui2_slider.h"

GuiRadarZoomSlider::GuiRadarZoomSlider(GuiContainer* owner, string id, float min_distance, float max_distance, float start_value, GuiRadarView* radar)
: GuiSlider(owner, id, max_distance, min_distance, start_value,
    [this](float value)
    {
        this->radar->setDistance(value);
    }
), radar(radar), min_distance(min_distance), max_distance(max_distance), zoom_ref(max_distance)
{
    addOverlay()
        ->setOverlayPrefix(tr("zoom-slider", "Zoom: "))
        ->setOverlaySuffix(tr("zoom-slider", "x"))
        ->setOverlayScale(zoom_ref)
        ->setOverlayInvertedScale(true)
        ->setOverlayPrecision(label_precision);
}

void GuiRadarZoomSlider::applyDistance(float view_distance)
{
    if (min_distance > max_distance) min_distance = max_distance;
    view_distance = std::clamp(view_distance, min_distance, max_distance);
    radar->setDistance(view_distance);
    GuiBasicSlider::setValue(view_distance);
}

GuiRadarZoomSlider* GuiRadarZoomSlider::setRange(float new_max, float new_min)
{
    max_distance = new_max;
    min_distance = new_min;
    if (!custom_zoom_ref)
    {
        zoom_ref = new_max;
        setOverlayScale(zoom_ref);
    }
    GuiBasicSlider::setRange(new_max, new_min);
    return this;
}

GuiRadarZoomSlider* GuiRadarZoomSlider::setZoomReference(float ref)
{
    zoom_ref = ref;
    custom_zoom_ref = true;
    setOverlayScale(zoom_ref);
    return this;
}

GuiRadarZoomSlider* GuiRadarZoomSlider::setLabelPrecision(int precision)
{
    label_precision = precision;
    setOverlayPrecision(label_precision);
    applyDistance(getValue());
    return this;
}

GuiRadarZoomSlider* GuiRadarZoomSlider::setValue(float value)
{
    applyDistance(value);
    return this;
}

bool GuiRadarZoomSlider::onMouseWheelScroll(glm::vec2 position, float value)
{
    applyDistance(radar->getDistance() * (1.0f - value * 0.1f));
    return true;
}
