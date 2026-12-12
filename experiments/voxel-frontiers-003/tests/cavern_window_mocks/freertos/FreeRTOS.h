#pragma once
using TaskHandle_t=void*;
using SemaphoreHandle_t=void*;
constexpr int configMAX_PRIORITIES=25,portNUM_PROCESSORS=2,pdPASS=1,pdTRUE=1,portMAX_DELAY=65535;
inline auto xSemaphoreCreateBinary(){return static_cast<void*>(nullptr);}
inline void vSemaphoreDelete(void*){}
inline void xSemaphoreTake(void*,int){}
inline void xSemaphoreGive(void*){}
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,unsigned,void*,unsigned,void**,int){return 0;}
inline void xTaskNotifyGive(void*){}
inline void vTaskDelete(void*){}
inline unsigned uxTaskGetStackHighWaterMark(void*){return 0;}
inline void ulTaskNotifyTake(int,int){}
inline void vTaskSuspend(void*){}
