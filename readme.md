Trevor Chesley 4582979


# Wowki Equations

The equation in wokwi uses an magic constant 2000, and doesn't explain why its there. The equation likely works and is a rough estimation, however its easier
to just use the voltage divider equation Rm = Vm*R1 / (Vi - Vm).



# Question 1

In practice, each tasks period is accurate. With second highest priority, my log message always printed the time period between logs as 1 second. For the sensor readings, because it uses the DelayTaskUntil, it has a consistent time reference. It also has the highest priority so it runs at consistent intervals. I could see no visible stutter or delay in the print/LED tasks. vTaskDelayUntil provides a more stable period because it calculates the exact amount of ticks from when the task began to when it needs to exit the blocked state. It doesn't depend on when the delayuntil is called. This is what contributes to the jitter when using vTaskDelay, it begins its delay right after being called, not when the task begins.


# Question 2

For example, if the LED is in the middle of its task when the sensor becomes ready, the scheduler would immediatly switch over to the sensor task due to higher priority, return where it left off in the LED task after. The task would choose the sensor because its priorty is higher then what was currently running. At 1 tick, the sensor task runs, delaying until tick 5. For ticks 2-4, the LED and print tasks could run. At tick 5, the LED task moves from blocked to ready, but because the sensor task does also, it gets prempted by the sensor task.


# Question 3

If a higher priority task took a long time, it would starve lower priority tasks and could introduce major stutter. If the task exceeded its tick, then even if a lower priority task delayed a certain amount of ticks, it could be starved for extra ticks as well. Missed prints, toggles, and staggered timing could occur. Say there was an even higher priority task above the sensor. If it starved the sensor, then the alert about threshold LUX values could be missed. In my space example, it could block light from solar panels, shutting down the entire satellite. A system designer could lower the priorty of computation heavy tasks if possible, break up the task into mutliple small ones, adjusting prioritys if possible. They could also assign certain amounts of computation heavy tasks to different cores, spreading out the workload. 

# Question 4

vTaskDelayUntil provides more exact timing the vTaskDelay. It uses the last time it was awake, and adds the delay to that, instead of just adding it to when the vTaskDelay gets ran. If a task gets preempted before running vTaskDelay, then returns after another task runs, it wont account for the time lost. If the sensor used vTaskDelay, then the amount of time it taskes the code before TaskDelay is called wouldnt be accounted for, and could add up after many iterations. vTaskDelay is accetanle for an LED, becasue exact timing isn't needed, it just needs to be able to blink periodically.


# Question 5

The first task is the LED blinking. This could be important if the satellite had a camera on board, showing the LED to make sure it wasn't stuck in a loop somewhere. All it needs to do is blink so lowest priority is okay. The Second printing task tells operators when it is tranmitting data. It helps debug issues and log what events occurred when. This is soft deadline so a medium priority is okay. The sensor task is the most important. It checks the levels of light hitting the solar arrays, and if the satellite is not positioned right could be starved for electricty. It is critical to catch this early so the satellite doesn't die, so highest priorty. 
