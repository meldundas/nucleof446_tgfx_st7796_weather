#include <gui/screen_screen/screenView.hpp>
#include <stdio.h>
#include <texts/TextKeysAndLanguages.hpp>

screenView::screenView()
{
}

void screenView::setupScreen()
{
    screenViewBase::setupScreen();
    counter = 200;
    lux.setWildcard(luxBuffer);

}

void screenView::tearDownScreen()
{
    screenViewBase::tearDownScreen();
}



void screenView::setBmp(float temp, float pressure, float humidity)
{
    float pressure_mb = pressure / 256.0f / 100.0f; // Convert Pa to mb

    Unicode::snprintfFloat(textTemperatureBuffer, TEXTTEMPERATURE_SIZE, "%.1f", temp);
    textTemperature.setWildcard(textTemperatureBuffer);
    textTemperature.invalidate();

    Unicode::snprintfFloat(textPressureBuffer, TEXTPRESSURE_SIZE, "%.0f", pressure_mb);
    textPressure.setWildcard(textPressureBuffer);
    textPressure.invalidate();

    Unicode::snprintfFloat(textHumidityBuffer, TEXTHUMIDITY_SIZE, "%.0f", humidity);
    textHumidity.setWildcard(textHumidityBuffer);
    textHumidity.invalidate();

    // Weather Icon Logic
    if (wi_day_sunny.isVisible()) wi_day_sunny.invalidate();
    if (wi_day_rain.isVisible()) wi_day_rain.invalidate();
    if (wi_day_cloudy.isVisible()) wi_day_cloudy.invalidate();

    wi_day_sunny.setVisible(false);
    wi_day_rain.setVisible(false);
    wi_day_cloudy.setVisible(false);

    int p_val = (int)(pressure_mb + 0.5f); // Round to nearest integer to match %.0f display
    if (p_val >= 1200)
    {
        wi_day_sunny.setVisible(true);
    }
    else if (p_val <= 1000)
    {
        wi_day_rain.setVisible(true);
    }
    else if (p_val >= 1005 && p_val <= 1195)
    {
        wi_day_cloudy.setVisible(true);
    }

    if (wi_day_sunny.isVisible()) wi_day_sunny.invalidate();
    if (wi_day_rain.isVisible()) wi_day_rain.invalidate();
    if (wi_day_cloudy.isVisible()) wi_day_cloudy.invalidate();
}

void screenView::updateTrend(ModelListener::Trend trend)
{
    if (up.isVisible()) up.invalidate();
    if (down.isVisible()) down.invalidate();

    up.setVisible(false);
    down.setVisible(false);

    if (trend == ModelListener::TREND_UP)
    {
        up.setVisible(true);
    }
    else if (trend == ModelListener::TREND_DOWN)
    {
        down.setVisible(true);
    }

    if (up.isVisible()) up.invalidate();
    if (down.isVisible()) down.invalidate();
}

void screenView::setLux(uint16_t value)
{
    Unicode::snprintf(luxBuffer, LUX_BUFFER_SIZE, "%d", value);
    lux.setWildcard(luxBuffer);
    lux.invalidate();
}


