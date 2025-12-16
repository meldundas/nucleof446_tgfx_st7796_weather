#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#include <cstdint>
#include <cstdio> // Required for printf

extern float temp_C;
extern uint32_t press_Pa;
extern float hum_RH;
extern uint16_t lux_val;

Model::Model() : modelListener(0), count(0), tickCounter(0), historyIndex(0), historyCount(0), trendTickCounter(0)
{

}

void Model::tick()
{
    tickCounter++;
    trendTickCounter++;

    // 1-minute trend logic
    if (trendTickCounter >= TICKS_PER_MINUTE)
    {
        trendTickCounter = 0;
        
        // Store current pressure
        pressureHistory[historyIndex] = press_Pa;
        historyIndex = (historyIndex + 1) % HISTORY_SIZE;
        if (historyCount < HISTORY_SIZE)
        {
            historyCount++;
        }

        // Calculate Trend
        if (historyCount > 1)
        {
            // Latest value is at the index before the current insertion point
            int latestIdx = (historyIndex - 1 + HISTORY_SIZE) % HISTORY_SIZE;
            uint32_t latestVal = pressureHistory[latestIdx];

            // Oldest value
            // If full, oldest is at historyIndex (which was just overwritten? No, wait.)
            // If full (count == size), we just overwrote the oldest value at historyIndex with the new value.
            // So the *new* oldest value is at (historyIndex) (which is the next one to be overwritten).
            // Example: [Oldest, Mid, Newest] -> idx points to Oldest.
            // Write New: [New, Mid, Newest] -> idx points to Mid.
            // So oldest is at idx.
            
            // Wait, let's re-verify.
            // Size 3.
            // Init: [_,_,_], idx=0, cnt=0
            // Add A: [A,_,_], idx=1, cnt=1. Latest=A. Oldest (idx 0)=A. Trend: Flat.
            // Add B: [A,B,_], idx=2, cnt=2. Latest=B. Oldest (idx 0)=A. Trend: B vs A.
            // Add C: [A,B,C], idx=0, cnt=3. Latest=C. Oldest (idx 0)=A. Trend: C vs A.
            // Add D: [D,B,C], idx=1, cnt=3. Latest=D. Oldest (idx 1)=B. Trend: D vs B.
            
            int oldestIdx = 0;
            if (historyCount == HISTORY_SIZE)
            {
                oldestIdx = historyIndex;
            }
            
            uint32_t oldestVal = pressureHistory[oldestIdx];
            
            ModelListener::Trend trend = ModelListener::TREND_FLAT;
            if (latestVal > oldestVal)
            {
                trend = ModelListener::TREND_UP;
            }
            else if (latestVal < oldestVal)
            {
                trend = ModelListener::TREND_DOWN;
            }
            
            if (modelListener != 0)
            {
                modelListener->updateTrend(trend);
            }
        }
    }

    //printf("Model::tick() called, tickCounter: %d\r\n", tickCounter); // Debug print
    // Temporarily remove condition for debugging
     if (tickCounter >= 200)
    {
        if(modelListener != 0)
        {
            modelListener->newBmpValue(temp_C, press_Pa, hum_RH);
            modelListener->updateLux(lux_val);
        }
        tickCounter = 0; // Don't reset if condition is removed
    }
}
