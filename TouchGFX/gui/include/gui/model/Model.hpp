#ifndef MODEL_HPP
#define MODEL_HPP

#include <cstdint>

class ModelListener;


class Model

{

public:

    Model();



    void bind(ModelListener* listener)

    {

        modelListener = listener;

    }



    void tick();



        int getCount()

        {

            return count;

        }



        void setCount(int value)

        {

            count = value;

        }



protected:

    ModelListener* modelListener;

    int count;

    int tickCounter;



    static const int HISTORY_SIZE = 15;

    static const int TICKS_PER_MINUTE = 60 * 60; // Assuming 60Hz

    uint32_t pressureHistory[HISTORY_SIZE];

    int historyIndex;

    int historyCount;

    int trendTickCounter;

};

#endif // MODEL_HPP
