// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include <M5Unified.h>
#include "Scene.h"
using demo::Canvas;
demo::Scene scene;
demo::Buffer<uint16_t, 240 * 135> screen;
SemaphoreHandle_t startJob, finished;
bool ready = false, paused = false, stats = false;
uint32_t previous = 0;

void worker(void *) {
    for (;;) {
        xSemaphoreTake(startJob, portMAX_DELAY);
        scene.draw(Canvas{screen.p.get(), 0, 120});
        xSemaphoreGive(finished);
    }
}
void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    M5.Display.setRotation(1);
    M5.Display.setBrightness(190);
    // pushImage receives native RGB565 words, not wire-order bytes.
    M5.Display.setSwapBytes(true);
    M5.Display.fillScreen(TFT_BLACK);
    startJob = xSemaphoreCreateBinary();
    finished = xSemaphoreCreateBinary();
    if (!startJob || !finished || !screen.alloc() || !scene.begin() ||
        xTaskCreatePinnedToCore(worker, "left", 6144, nullptr, 1, nullptr, 0) != pdPASS) {
        M5.Display.println("Not enough memory");
        return;
    }
    previous = millis();
    ready = true;
}
void loop() {
    M5.update();
    if (!ready) {
        delay(100);
        return;
    }
    uint32_t now = millis(), dt = now - previous;
    previous = now;
    if (M5.BtnA.wasHold())
        paused = !paused;
    if (M5.BtnB.wasHold())
        stats = !stats;
    if (!paused) {
        if (M5.BtnA.wasClicked())
            scene.action();
        if (M5.BtnB.wasClicked())
            scene.mode();
        float x, y, z;
        if (M5.Imu.isEnabled() && M5.Imu.getAccel(&x, &y, &z)) {
            static bool anchored = false;
            static float ox, oy, dx, dy;
            if (!anchored) {
                ox = x;
                oy = y;
                anchored = true;
            }
            dx += .3f * ((y - oy) * 2 - dx);
            dy += .3f * ((x - ox) * 2 - dy);
            scene.tilt(dx, dy);
        }
    }
    uint32_t a = micros();
    if (!paused)
        scene.step(dt > 100 ? 100 : dt);
    uint32_t b = micros();
    if (!paused) {
        xSemaphoreGive(startJob);
        scene.draw(Canvas{screen.p.get(), 120, 240});
        xSemaphoreTake(finished, portMAX_DELAY);
    }
    uint32_t c = micros();
    M5.Display.pushImage((M5.Display.width() - 240) / 2, (M5.Display.height() - 135) / 2, 240, 135,
                         screen.p.get());
    if (paused)
        M5.Display.drawString("PAUSE", 100, 63);
    if (stats) {
        char msg[64];
        snprintf(msg, sizeof msg, "%lu FPS S%lu R%lu %luK", (unsigned long)(1000 / (dt ? dt : 1)),
                 (unsigned long)((b - a) / 1000), (unsigned long)((c - b) / 1000),
                 (unsigned long)(ESP.getFreeHeap() / 1024));
        M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
        M5.Display.drawString(msg, 2, 18);
    }
    uint32_t used = millis() - now;
    delay(used < 25 ? 25 - used : 1);
}
