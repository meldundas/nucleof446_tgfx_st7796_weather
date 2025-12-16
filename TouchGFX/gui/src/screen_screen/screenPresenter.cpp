#include <gui/screen_screen/screenView.hpp>
#include <gui/screen_screen/screenPresenter.hpp>
#include <cstdio> // Required for printf

screenPresenter::screenPresenter(screenView& v)
    : view(v)
{

}

void screenPresenter::activate()
{

}

void screenPresenter::deactivate()
{

}



void screenPresenter::newBmpValue(float temp, float pressure, float humidity)

{

       view.setBmp(temp, pressure, humidity);

}

void screenPresenter::updateLux(uint16_t value)
{
    view.setLux(value);
}

void screenPresenter::updateTrend(ModelListener::Trend trend)
{
    view.updateTrend(trend);
}




