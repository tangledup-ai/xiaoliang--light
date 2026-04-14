#ifndef _LIANGJI_LIGHT_H_
#define _LIANGJI_LIGHT_H_

#include <driver/i2c_master.h>
#include <driver/ledc.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>

#include "application.h"
#include "button.h"
#include "codecs/no_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "esp_video.h"
#include "led/circular_strip.h"
#include "mcp_server.h"
#include "liangji_emoji_display.h"
#include "power_manager.h"
#include "system_reset.h"
#include "websocket_control_server.h"
#include "wifi_board.h"

#define TAG "LiangjiLight"

extern void InitializeLiangjiController(const HardwareConfig& hw_config, CircularStrip* led_strip);

class LiangjiLight : public WifiBoard {
private:
    LcdDisplay* display_;
    PowerManager* power_manager_;
    Button boot_button_;
    WebSocketControlServer* ws_control_server_;
    HardwareConfig hw_config_;
    AudioCodec* audio_codec_;
    i2c_master_bus_handle_t i2c_bus_;
    EspVideo* camera_;
    bool has_camera_;
    LiangjiCameraType camera_type_;
    CircularStrip* led_strip_;

    bool DetectHardwareVersion();
    void InitializePowerManager();
    void InitializeSpi();
    void InitializeLcdDisplay();
    void InitializeButtons();
    void InitializeLedStrip();
    void InitializeWebSocketControlServer();
    bool InitializeCamera();
    void InitializeAudioCodec();

public:
    LiangjiLight();

    const HardwareConfig& GetHardwareConfig() const { return hw_config_; }
    LiangjiCameraType GetCameraType() const { return camera_type_; }

    virtual AudioCodec* GetAudioCodec() override;
    virtual Display* GetDisplay() override;
    virtual Backlight* GetBacklight() override;
    virtual bool GetBatteryLevel(int& level, bool& charging, bool& discharging) override;
    virtual Camera* GetCamera() override;
    virtual Led* GetLed() override;

private:
    void StartNetwork() override;
};

#endif  // _LIANGJI_LIGHT_H_
