#ifndef _LED_STRIP_CONTROLLER_H_
#define _LED_STRIP_CONTROLLER_H_

#include "led/circular_strip.h"
#include "mcp_server.h"
#include <esp_log.h>

class LedStripController {
public:
    explicit LedStripController(CircularStrip* led_strip)
        : led_strip_(led_strip), brightness_level_(4) {
        led_strip_->SetBrightness(LevelToBrightness(brightness_level_), 4);

        auto& mcp_server = McpServer::GetInstance();

        // 设置模式
        mcp_server.AddTool(
            "self.liangji.led.set_mode",
            "设置LED灯带模式。mode: 模式名称，可选值：off(关闭/恢复自动), static(静态), breath(呼吸), rainbow(彩虹), scroll(流水), blink(闪烁)",
            PropertyList({Property("mode", kPropertyTypeString, "static")}),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string mode_str = properties["mode"].value<std::string>();
                if (mode_str == "off") {
                    // off模式恢复自动状态控制
                    led_strip_->SetOverrideMode(false);
                    return "LED灯带已关闭，恢复自动状态控制";
                } else if (mode_str == "static") {
                    ApplyCurrentColor();
                } else if (mode_str == "breath") {
                    led_strip_->Breathe({0, 0, 0}, current_color_, 10, true);
                } else if (mode_str == "rainbow") {
                    StripColor low = {0, 0, 0};
                    uint8_t br = static_cast<uint8_t>(LevelToBrightness(brightness_level_));
                    StripColor high = {br, br, br};
                    led_strip_->Scroll(low, high, 3, 80, true);
                } else if (mode_str == "scroll") {
                    StripColor low = {0, 0, 0};
                    led_strip_->Scroll(low, current_color_, 3, 100, true);
                } else if (mode_str == "blink") {
                    led_strip_->Blink(current_color_, 500, true);
                } else {
                    return "错误：无效的模式。可选值：off, static, breath, rainbow, scroll, blink";
                }
                current_mode_ = mode_str;
                return "LED模式已设置为: " + mode_str;
            });

        // 设置颜色
        mcp_server.AddTool(
            "self.liangji.led.set_color",
            "设置LED灯带颜色（RGB格式）。r: 红色(0-255), g: 绿色(0-255), b: 蓝色(0-255)",
            PropertyList({Property("r", kPropertyTypeInteger, 255, 0, 255),
                          Property("g", kPropertyTypeInteger, 255, 0, 255),
                          Property("b", kPropertyTypeInteger, 255, 0, 255)}),
            [this](const PropertyList& properties) -> ReturnValue {
                int r = properties["r"].value<int>();
                int g = properties["g"].value<int>();
                int b = properties["b"].value<int>();
                current_color_ = {static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b)};
                ApplyMode(current_mode_);
                return "LED颜色已设置为 RGB(" + std::to_string(r) + ", " + std::to_string(g) + ", " + std::to_string(b) + ")";
            });

        // 设置亮度
        mcp_server.AddTool(
            "self.liangji.led.set_brightness",
            "设置LED灯带亮度。brightness: 亮度值(0-255)，0为关闭，255为最亮",
            PropertyList({Property("brightness", kPropertyTypeInteger, 128, 0, 255)}),
            [this](const PropertyList& properties) -> ReturnValue {
                int brightness = properties["brightness"].value<int>();
                brightness_level_ = (brightness * 8 + 127) / 255;
                if (brightness_level_ > 8) brightness_level_ = 8;
                led_strip_->SetBrightness(LevelToBrightness(brightness_level_), 4);
                ESP_LOGI("LedStripController", "设置亮度: %d (等级 %d)", brightness, brightness_level_);
                return "LED亮度已设置为: " + std::to_string(brightness);
            });

        // 设置速度
        mcp_server.AddTool(
            "self.liangji.led.set_speed",
            "设置LED动画速度。speed: 速度等级(1-10)，1为最慢，10为最快",
            PropertyList({Property("speed", kPropertyTypeInteger, 5, 1, 10)}),
            [this](const PropertyList& properties) -> ReturnValue {
                int speed = properties["speed"].value<int>();
                current_speed_ = speed;
                ApplyMode(current_mode_);
                return "LED动画速度已设置为: " + std::to_string(speed);
            });

        // 关闭灯带
        mcp_server.AddTool(
            "self.liangji.led.off",
            "关闭LED灯带，恢复自动状态控制",
            PropertyList(),
            [this](const PropertyList& properties) -> ReturnValue {
                current_mode_ = "off";
                led_strip_->SetOverrideMode(false);
                return "LED灯带已关闭，恢复自动状态控制";
            });

        // 获取状态
        mcp_server.AddTool(
            "self.liangji.led.get_status",
            "获取LED灯带当前状态",
            PropertyList(),
            [this](const PropertyList& properties) -> ReturnValue {
                std::string status = "{\"mode\":\"" + current_mode_ +
                                     "\",\"r\":" + std::to_string(current_color_.red) +
                                     ",\"g\":" + std::to_string(current_color_.green) +
                                     ",\"b\":" + std::to_string(current_color_.blue) +
                                     ",\"brightness_level\":" + std::to_string(brightness_level_) + "}";
                return status;
            });

        ESP_LOGI("LedStripController", "LED灯带控制器初始化完成（基于RMT驱动）");
    }

private:
    CircularStrip* led_strip_;
    int brightness_level_;
    StripColor current_color_ = {255, 255, 255};
    std::string current_mode_ = "static";
    int current_speed_ = 5;

    int LevelToBrightness(int level) const {
        if (level < 0) level = 0;
        if (level > 8) level = 8;
        return (1 << level) - 1;  // 2^n - 1
    }

    void ApplyCurrentColor() {
        led_strip_->SetAllColor(current_color_, true);
    }

    void ApplyMode(const std::string& mode) {
        if (mode == "off") {
            led_strip_->SetOverrideMode(false);
        } else if (mode == "static") {
            ApplyCurrentColor();
        } else if (mode == "breath") {
            int interval = (11 - current_speed_) * 5 + 5;
            led_strip_->Breathe({0, 0, 0}, current_color_, interval, true);
        } else if (mode == "rainbow") {
            StripColor low = {0, 0, 0};
            uint8_t br = static_cast<uint8_t>(LevelToBrightness(brightness_level_));
            StripColor high = {br, br, br};
            int interval = (11 - current_speed_) * 10 + 30;
            led_strip_->Scroll(low, high, 3, interval, true);
        } else if (mode == "scroll") {
            StripColor low = {0, 0, 0};
            int interval = (11 - current_speed_) * 10 + 50;
            led_strip_->Scroll(low, current_color_, 3, interval, true);
        } else if (mode == "blink") {
            int interval = (11 - current_speed_) * 50 + 100;
            led_strip_->Blink(current_color_, interval, true);
        } else {
            ApplyCurrentColor();
        }
    }
};

#endif  // _LED_STRIP_CONTROLLER_H_
