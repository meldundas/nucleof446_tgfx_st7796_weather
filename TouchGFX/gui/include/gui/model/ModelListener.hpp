#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
#include <cstdint>

class ModelListener
{
public:
    ModelListener() : model(0) {}
    
    virtual ~ModelListener() {}

    enum Trend
    {
        TREND_UP,
        TREND_DOWN,
        TREND_FLAT
    };

    virtual void newBmpValue(float temp, float press, float hum) {}
    virtual void updateLux(uint16_t val) {}
    virtual void updateTrend(Trend trend) {}

    /**
     * Bind this ModelListener with the Model.
     */
    void bind(Model* m)
    {
        model = m;
    }

protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
