/* --------------------------------------------------------------
   Application: 02 - Rev2
   Release Type: Baseline Preemption
   Class: Real Time Systems - Su 2025
   Author: [T Chesley] 
   Email: [tr981065@ucf.edu]
   AI Use: Commented inline -- None
---------------------------------------------------------------*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "math.h"

#define LED_PIN GPIO_NUM_2  // Using GPIO2 for the LED
#define LDR_PIN GPIO_NUM_32
#define LDR_ADC_CHANNEL ADC1_CHANNEL_4  //GPIO pin 32s ADC channel

///TODO9: Adjust Task to blink an LED at 1 Hz (1000 ms period: 500 ms ON, 500 ms OFF);
//Consider supressing the output
void status_space_led(void *pvParameters) {  //Not your average LED
    bool led_status = false;
    //TickType_t currentTime = pdTICKS_TO_MS( xTaskGetTickCount() );

    while (1) {
        
        //currentTime = pdTICKS_TO_MS( xTaskGetTickCount() );
        
        gpio_set_level(LED_PIN, led_status);
        led_status = led_status ^ 1;  //TODO: toggle state for next loop 
        
        //printf("LED Cycle %d\n", led_status);
        vTaskDelay(pdMS_TO_TICKS(500)); // Delay for 500 ms using MS to Ticks Function vs alternative which is MS / ticks per ms
       
    
    }
    vTaskDelete(NULL); // We'll never get here; tasks run forever
}

//TODO10: Task to print a message every 1000 ms (1 seconds)
void log_status(void *pvParameters) {
    TickType_t currentTime = pdTICKS_TO_MS( xTaskGetTickCount() );
    TickType_t previousTime = 0;
    while (1) {
        previousTime = currentTime;
        currentTime = pdTICKS_TO_MS( xTaskGetTickCount() );
        
        // Prints a periodic message based on a thematic area. Output a timestamp (ms) and period (ms)
        printf("Data transmitting [Time since last transmit %lu]\n", currentTime-previousTime);
        vTaskDelay(pdMS_TO_TICKS(1000)); // Delay for 1000 ms
    }
    vTaskDelete(NULL); // We'll never get here; tasks run forever
}

//TODO11: Create new task for sensor reading every 500ms
void monitor_lux(void *pvParameters) {
    //TODO110 Configure ADC (12-bit width, 0-3.3V range with 11dB attenuation)
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(LDR_ADC_CHANNEL, ADC_ATTEN_DB_11);

    // Sensor Values
    float gamma = 0.7;
    float Rl = 50.0;
    // Variables to compute LUX
    int raw;
    float Vmeasure = 0.;
    float Rmeasure = 0.;
    float lux = 0.;
    // Variables for moving average
    int AVG_WINDOW = 10;
    int luxreadings[AVG_WINDOW];
    for(int i=0; i<AVG_WINDOW; i++) {
        luxreadings[i] = 0;
    }
    int idx = 0;
    float sum = 0;

    //TODO11a consider where AVG_WINDOW is defined, it could be here, or global value 
    //int AVG_WINDOW = 10;  Moved it above before creating the luxreadings array
    int SENSOR_THRESHOLD = 800;

    //See TODO 99
    // Pre-fill the readings array with an initial sample to avoid startup anomaly
    for(int i = 0; i < AVG_WINDOW; ++i) {
        raw =  adc1_get_raw(LDR_ADC_CHANNEL);
        Vmeasure = raw / 4096. * 3.3; //TODO11b correct this with the equation seen earlier
        Rmeasure = (Vmeasure * 10000)  /  (3.3 - Vmeasure); //TODO11c correct this with the equation seen earlier
        lux = pow( (Rl * pow(10,3) * pow(10,gamma) / Rmeasure) ,(1/gamma)); //TODO11d correct this with the equation seen earlier
        luxreadings[i] = lux;
        sum += luxreadings[i];
    }

    const TickType_t periodTicks = pdMS_TO_TICKS(500); // e.g. 500 ms period
    TickType_t lastWakeTime = xTaskGetTickCount(); // initialize last wake time

    while (1) {
        // Read current sensor value
        raw = adc1_get_raw(LDR_ADC_CHANNEL);
        //printf("**raw **: Sensor %d\n", raw);

        // Compute LUX
        Vmeasure = raw / 4096. * 3.3; //TODO11e correct this with the equation seen earlier
        Rmeasure = (Vmeasure * 10000)  /  (3.3 - Vmeasure); //TODO11f correct this with the equation seen earlier
        lux = pow( (Rl * pow(10,3) * pow(10,gamma) / Rmeasure) ,(1/gamma)); //TODO11g correct this with the equation seen earlier
       
        // Update moving average buffer 
        sum -= luxreadings[idx];       // remove oldest value from sum
        
        luxreadings[idx] = lux;        // place new reading
        sum += lux;                 // add new value to sum
        idx = (idx + 1) % AVG_WINDOW;
        int avg = sum / AVG_WINDOW; // compute average

        //TODO11h Check threshold and print alert if exceeded or below based on context
        if (avg <= SENSOR_THRESHOLD) {
            printf("**Alert**: Sensor average %d low! Solar Panels may not be getting light\n", avg);
        } else {
          //TODO11i
          printf("LUX average value: %d\n", avg);
        }
        //TODO11j: Print out time period [to help with answering Eng/Analysis quetionst (hint check Application Solution #1 )
        //https://wokwi.com/projects/430683087703949313
        //TODO11k Replace vTaskDelay with vTaskDelayUntil with parameters &lastWakeTime and periodTicks
        vTaskDelayUntil(&lastWakeTime, periodTicks);

    }
}

void app_main() {
    // Initialize LED GPIO     
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);

    //Initilize LDR Pin, set it to input
    gpio_reset_pin(LDR_PIN);
    gpio_set_direction(LDR_PIN, GPIO_MODE_INPUT);

    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(LDR_ADC_CHANNEL, ADC_ATTEN_DB_11);

// Instantiate/ Create tasks: 
    // . pointer to task function, 
    // . descriptive name, [has a max length; located in the FREERTOS_CONFIG.H]
    // . stack depth, 
    // . parameters [optional] = NULL 
    // . priority [0 = low], 
    // . pointer referencing this created task [optional] = NULL
    // Learn more here https://www.freertos.org/Documentation/02-Kernel/04-API-references/01-Task-creation/01-xTaskCreate
    
    // TODO7: Pin tasks to core 1    
    // Convert these xTaskCreate function calls to  xTaskCreatePinnedToCore() function calls
    // The new function takes one more parameter at the end (0 or 1);
    // pin all your tasks to core 1 

    // This is a special (custom) espressif FreeRTOS function
    // . pointer to task function, 
    // . descriptive name, [has a max length; located in the FREERTOS_CONFIG.H]
    // . stack depth, 
    // . parameters [optional] = NULL 
    // . priority [0 = low], 
    // . pointer referencing this created task [optional] = NULL
    // . core [0,1] to pin task too 
    // https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/system/freertos_additions.html#_CPPv423xTaskCreatePinnedToCore14TaskFunction_tPCKcK8uint32_tPCv11UBaseType_tPC12TaskHandle_tK10BaseType_t
    xTaskCreatePinnedToCore(status_space_led, "LED", 2048, NULL, 0, NULL, 1);
    xTaskCreatePinnedToCore(log_status, "STATUS", 2048, NULL, 1, NULL, 1);
    xTaskCreatePinnedToCore(monitor_lux, "SENSOR", 2048, NULL, 2, NULL, 1);

    // TODO8: Make sure everything still works as expected before moving on to TODO9 (above).

    //TODO12 Add in new Sensor task; make sure it has the correct priority to preempt 
    //the other two tasks.


    //TODO13: Make sure the output is working as expected and move on to the engineering
    //and analysis part of the application. You may need to make modifications for experiments. 
    //Make sure you can return back to the working version!
}