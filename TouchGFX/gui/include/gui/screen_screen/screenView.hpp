#ifndef SCREENVIEW_HPP
#define SCREENVIEW_HPP

#include <gui_generated/screen_screen/screenViewBase.hpp>
#include <gui/screen_screen/screenPresenter.hpp>

class screenView : public screenViewBase
{
public:
    screenView();
    virtual ~screenView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    void setBmp(float temp, float pressure, float humidity);
    void setLux(uint16_t value);
    void updateTrend(ModelListener::Trend trend);

    void setColorText(int value);

protected:
    int counter;
    touchgfx::TextArea testArea;
    static const uint16_t LUX_BUFFER_SIZE = 10;
    touchgfx::Unicode::UnicodeChar luxBuffer[LUX_BUFFER_SIZE];
};

#endif // SCREENVIEW_HPP
