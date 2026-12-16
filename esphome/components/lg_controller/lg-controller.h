#pragma once

#include <cmath>

#include "esphome.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/text_sensor/text_sensor.h"

static const char* const TAG = "lg-controller";

namespace esphome::lg_controller {

static constexpr size_t MIN_TEMP_SETPOINT = 16;
static constexpr size_t MAX_TEMP_SETPOINT = 30;

bool float_equal(float a, float b) {
    return std::abs(a - b) < 0.0001f;
}

class LgSwitch final : public switch_::Switch {
    void write_state(bool value) override {
        publish_state(value);
    }

public:
    void restore_and_set_mode(switch_::SwitchRestoreMode mode) {
        set_restore_mode(mode);
        if (auto state = get_initial_state_with_restore_mode()) {
            write_state(*state);
        }
    }
};

class LgSelect final : public select::Select {
    void control(const std::string& value) override {
        if (this->current_option() != value) {
            this->publish_state(value); 
        }
    }
};

class LgNumber final : public number::Number {
    void control(float value) override {
        if (!float_equal(this->state, value)) {
            this->publish_state(value); 
        }
    }
};

// The LG protocol always uses Celsius. The HA/ESPHome climate component internally
// converts between Fahrenheit and Celsius. Values from the Home Assistant room temperature sensor
// are not converted automatically so can be Celsius or Fahrenheit.
//
// Unfortunately LG uses their own Fahrenheit/Celsius mapping that's different from what you'd
// expect. For example, 78F is ~25.5C, but LG controllers will send 26C for 78F. A value of 25.5C
// would be interpreted by the AC as 77F.
//
// This class has some functions to convert between Fahrenheit, Celsius and "LG-Celsius" (values
// we send to or receive from the unit). This ensures Home Assistant and the LG unit always agree
// on the setpoint in Fahrenheit.
//
// These conversions are only used in Fahrenheit mode.
class TempConversion {
private:
    static constexpr int8_t FahToLGCel[] = {
        0  /* 32  */, 1  /* 33  */, 2  /* 34  */, 3  /* 35  */, 4  /* 36  */,
        5  /* 37  */, 6  /* 38  */, 7  /* 39  */, 8  /* 40  */, 10 /* 41  */,
        12 /* 42  */, 13 /* 43  */, 14 /* 44  */, 15 /* 45  */, 16 /* 46  */,
        17 /* 47  */, 18 /* 48  */, 19 /* 49  */, 20 /* 50  */, 21 /* 51  */,
        22 /* 52  */, 23 /* 53  */, 24 /* 54  */, 25 /* 55  */, 26 /* 56  */,
        27 /* 57  */, 28 /* 58  */, 30 /* 59  */, 32 /* 60  */, 33 /* 61  */,
        34 /* 62  */, 35 /* 63  */, 36 /* 64  */, 37 /* 65  */, 38 /* 66  */,
        39 /* 67  */, 40 /* 68  */, 41 /* 69  */, 42 /* 70  */, 43 /* 71  */,
        44 /* 72  */, 45 /* 73  */, 46 /* 74  */, 47 /* 75  */, 48 /* 76  */,
        50 /* 77  */, 52 /* 78  */, 53 /* 79  */, 54 /* 80  */, 55 /* 81  */,
        56 /* 82  */, 57 /* 83  */, 58 /* 84  */, 59 /* 85  */, 60 /* 86  */,
        61 /* 87  */, 62 /* 88  */, 63 /* 89  */, 64 /* 90  */, 65 /* 91  */,
        66 /* 92  */, 67 /* 93  */, 68 /* 94  */, 70 /* 95  */, 72 /* 96  */,
        73 /* 97  */, 74 /* 98  */, 75 /* 99  */, 76 /* 100 */, 77 /* 101 */,
        78 /* 102 */, 79 /* 103 */, 80 /* 104 */
    };
    static constexpr int8_t LGCelToCelAdjustment[] = {
         0 /* 0    */,  0 /* 0.5  */,  0 /* 1.0  */,  0 /* 1.5  */,  0 /* 2.0  */,
         1 /* 2.5  */,  1 /* 3.0  */,  1 /* 3.5  */,  1 /* 4.0  */,  0 /* 4.5  */,
         0 /* 5.0  */, -1 /* 5.5  */, -1 /* 6.0  */, -1 /* 6.5  */, -1 /* 7.0  */,
        -1 /* 7.5  */,  0 /* 8.0  */,  0 /* 8.5  */,  0 /* 9.0  */,  0 /* 9.5  */,
         0 /* 10.0 */,  0 /* 10.5 */,  0 /* 11.0 */,  0 /* 11.5 */,  0 /* 12.0 */,
         1 /* 12.5 */,  1 /* 13.0 */,  1 /* 13.5 */,  1 /* 14.0 */,  0 /* 14.5 */,
         0 /* 15.0 */, -1 /* 15.5 */, -1 /* 16.0 */, -1 /* 16.5 */, -1 /* 17.0 */,
        -1 /* 17.5 */,  0 /* 18.0 */,  0 /* 18.5 */,  0 /* 19.0 */,  0 /* 19.5 */,
         0 /* 20.0 */,  0 /* 20.5 */,  0 /* 21.0 */,  0 /* 21.5 */,  0 /* 22.0 */,
         1 /* 22.5 */,  1 /* 23.0 */,  1 /* 23.5 */,  1 /* 24.0 */,  0 /* 24.5 */,
         0 /* 25.0 */, -1 /* 25.5 */, -1 /* 26.0 */, -1 /* 26.5 */, -1 /* 27.0 */,
        -1 /* 27.5 */,  0 /* 28.0 */,  0 /* 28.5 */,  0 /* 29.0 */,  0 /* 29.5 */,
         0 /* 30.0 */,  0 /* 30.5 */,  0 /* 31.0 */,  0 /* 31.5 */,  0 /* 32.0 */,
         1 /* 32.5 */,  1 /* 33.0 */,  1 /* 33.5 */,  1 /* 34.0 */,  0 /* 34.5 */,
         0 /* 35.0 */, -1 /* 35.5 */, -1 /* 36.0 */, -1 /* 36.5 */, -1 /* 37.0 */,
        -1 /* 37.5 */,  0 /* 38.0 */,  0 /* 38.5 */,  0 /* 39.0 */,  0 /* 39.5 */,
         0 /* 40.0 */
    };

public:
    // Convert from Fahrenheit to LG-Celsius (using the LG-compatible conversion).
    static float fahrenheit_to_lgcelsius(float temp) {
        int temp_int = int(round(temp));
        if (temp_int < 32 || temp_int > 104) {
            return esphome::fahrenheit_to_celsius(temp);
        }
        int8_t val = FahToLGCel[temp_int - 32];
        return float(val / 2) + ((val & 1) ? 0.5f : 0.0f);
    }
    // Convert an LG-Celsius value to Celsius. This is done to ensure the LG unit and HA agree
    // on the value in Fahrenheit. For example, the unit sends 78F as 26C (LG Celsius), but HA
    // would convert this to 78.8F => 79F. To work around this, we adjust 26C to 25.5C because
    // this maps to 78F in HA.
    static float lgcelsius_to_celsius(float temp) {
        int index = int(temp * 2);
        if (index < 0 || index >= sizeof(LGCelToCelAdjustment)) {
            return temp;
        }
        int8_t adjustment = LGCelToCelAdjustment[index];
        if (adjustment == -1) {
            return temp - 0.5;
        }
        if (adjustment == 1) {
            return temp + 0.5;
        }
        return temp;
    }
    static float celsius_to_lgcelsius(float temp) {
        float fahrenheit = esphome::celsius_to_fahrenheit(temp);
        return fahrenheit_to_lgcelsius(fahrenheit);
    }
};
constexpr int8_t TempConversion::FahToLGCel[];
constexpr int8_t TempConversion::LGCelToCelAdjustment[];

class LgController final : public climate::Climate, public uart::UARTDevice, public Component {
    static constexpr size_t MsgLen = 13;

    climate::ClimateTraits supported_traits_{};

    InternalGPIOPin& rx_pin_;
    esphome::sensor::Sensor* temperature_sensor_;

    LgSelect& vane_select_1_;
    LgSelect& vane_select_2_;
    LgSelect& vane_select_3_;
    LgSelect& vane_select_4_;
    LgSelect& overheating_select_;

    LgNumber& fan_speed_slow_;
    LgNumber& fan_speed_low_;
    LgNumber& fan_speed_medium_;
    LgNumber& fan_speed_high_;

    LgNumber& sleep_timer_;

    esphome::sensor::Sensor& error_code_;
    esphome::sensor::Sensor& pipe_temp_in_;
    esphome::sensor::Sensor& pipe_temp_mid_;
    esphome::sensor::Sensor& pipe_temp_out_;
    esphome::sensor::Sensor* power_consumption_;
    esphome::sensor::Sensor* current_power_;
    esphome::sensor::Sensor* humidity_;
    esphome::sensor::Sensor* fan_operation_time_;
    esphome::sensor::Sensor* indoor_unit_operation_time_;
    esphome::sensor::Sensor* precise_room_temperature_;
    esphome::sensor::Sensor* overcooling_;
    esphome::sensor::Sensor* cooling_thermal_off_fan_;
    esphome::sensor::Sensor* temperature_control_step_ = nullptr;
    esphome::sensor::Sensor* static_pressure_step_ = nullptr;
    esphome::sensor::Sensor* continuous_fan_ = nullptr;
    esphome::sensor::Sensor* temperature_based_fan_auto_ = nullptr;
    esphome::text_sensor::TextSensor* advanced_settings_raw_ = nullptr;
    esphome::text_sensor::TextSensor* extended_settings_raw_ = nullptr;
    esphome::text_sensor::TextSensor* installer_settings_raw_ = nullptr;
    esphome::text_sensor::TextSensor* capabilities_raw_ = nullptr;

    // Last 0xCE.00/10/11/12 sub-frames from the unit, for extended_settings_raw.
    uint8_t last_recv_type_e_settings_[4][MsgLen] = {};
    esphome::binary_sensor::BinarySensor& defrost_;
    esphome::binary_sensor::BinarySensor& preheat_;
    esphome::binary_sensor::BinarySensor& outdoor_;
    esphome::binary_sensor::BinarySensor& auto_dry_active_;
    uint32_t last_outdoor_change_millis_ = 0;

    LgSwitch& purifier_;
    LgSwitch& internal_thermistor_;
    LgSwitch& auto_dry_;

    uint8_t recv_buf_[MsgLen] = {};
    uint32_t recv_buf_len_ = 0;
    uint32_t last_recv_millis_ = 0;

    // Last received 0xC8 message.
    uint8_t last_recv_status_[MsgLen] = {};

    // Last received 0xCA message.
    uint8_t last_recv_type_a_settings_[MsgLen] = {};

    // Last received 0xCB message.
    uint8_t last_recv_type_b_settings_[MsgLen] = {};

    // Track repeated status messages to handle edge case with
    // corrupted messages.
    uint8_t repeated_status_[MsgLen] = {};
    uint8_t repeated_status_count_ = 0;
    static const uint8_t repeated_status_threshold_ = 2;

    // Heat stall nudge (set_wire_temp_cap): an upper bound, in °C, on the room temperature
    // transmitted to the unit. A lease: it applies only while refreshed within
    // wire_temp_cap_lease_ms_, so a caller that stops calling (a YAML bug, a stuck state
    // machine) cannot strand it. 0 = never set.
    float wire_temp_cap_c_ = NAN;
    uint32_t wire_temp_cap_ms_ = 0;
    static const uint32_t wire_temp_cap_lease_ms_ = 60UL * 1000UL;
    // Heat stall nudge, restart method (set_wire_temp_floor): a lower bound, in °C, on the
    // room temperature transmitted to the unit, to make it see the room as warm and stop
    // its compressor (thermo-off). Same lease as the cap.
    float wire_temp_floor_c_ = NAN;
    uint32_t wire_temp_floor_ms_ = 0;
    // The room temperature last put in a status frame (after the cap and rounding), in °C.
    // NAN until the first frame, and while the unit's own thermistor is in use.
    float last_wire_room_temp_ = NAN;

    // Heat stall nudge, setpoint method (set_wire_target_bump): °C added to the setpoint
    // transmitted to the unit, never to HA's. A lease like the cap above. bump_applied_c_
    // is what the status frames carry now (0 = none); a change of it goes out with the
    // changed flag, since the unit re-picks its heating step at a setpoint change.
    float wire_target_bump_c_ = 0;
    uint32_t wire_target_bump_ms_ = 0;
    static const uint32_t wire_target_bump_lease_ms_ = 60UL * 1000UL;
    float wire_target_bump_applied_c_ = 0;

    uint8_t send_buf_[MsgLen] = {};
    uint32_t last_sent_status_millis_ = 0;
    uint32_t last_sent_recv_type_b_millis_ = 0;
    uint32_t last_write_millis_ = 0;
    uint32_t last_line_busy_millis_ = 0;

    enum class PendingSendKind : uint8_t { None, Status, TypeA, TypeB, TypeE };
    PendingSendKind pending_send_ = PendingSendKind::None;

    bool pending_status_change_ = false;
    bool pending_type_a_settings_change_ = false;
    bool pending_type_b_settings_change_ = false;
    bool pending_type_b_timed_message_ = false;
    bool pending_type_e_settings_change_ = false;
    bool operation_mode_changed_ = false;
    bool user_changed_settings_ = false;

    bool is_initializing_ = true;
    bool waiting_for_first_status = true;

    // Reassert-after-unit-reset (opt-in, set_reassert_after_unit_reset). Some units drop
    // by themselves to OFF / 18 °C with the changed bit set when their supply is
    // interrupted -- on the way down and again at power-on. Adopting that would leave the
    // zone off; instead the board resends what it was last told (by HA, a restore from
    // flash, or a genuine unit-side change). Rate limited so a unit that keeps reverting
    // is not fought indefinitely (compressor short-cycling).
    bool reassert_after_unit_reset_ = false;
    bool have_intended_ = false;
    climate::ClimateMode intended_mode_ = climate::CLIMATE_MODE_OFF;
    float intended_target_ = 0;
    optional<climate::ClimateFanMode> intended_fan_mode_;
    bool reassert_suspended_ = false;
    uint8_t reasserts_in_window_ = 0;
    uint32_t reassert_window_start_millis_ = 0;
    uint32_t last_reassert_millis_ = 0;
    uint32_t reassert_total_ = 0;
    uint32_t last_unit_status_millis_ = 0;
    sensor::Sensor* unit_reset_reasserts_ = nullptr;
    uint32_t unit_restarts_ = 0;
    sensor::Sensor* unit_restarts_sensor_ = nullptr;
    sensor::Sensor* reported_fan_speed_ = nullptr;
    sensor::Sensor* filter_hours_left_ = nullptr;
    uint32_t unit_change_seq_ = 0;
    text_sensor::TextSensor* last_unit_change_ = nullptr;
    // Fired for each setting a slave (secondary) wall controller changed: "setpoint",
    // "mode", "power" or "fan". See process_status_message.
    CallbackManager<void(const std::string&)> wall_controller_change_callback_;
    // At most this many separate reset events reasserted per window, then accept the
    // reset and stop until the unit restarts or HA sends a new command.
    static const uint8_t max_reasserts_per_window_ = 3;
    static const uint32_t reassert_window_ms_ = 30UL * 60UL * 1000UL;
    // Frames of one reset event (the unit repeats each status 2-4 times) within this
    // long count as a single event.
    static const uint32_t reassert_event_ms_ = 10UL * 1000UL;
    // A unit status after this much silence means the unit has restarted.
    static const uint32_t unit_silence_restart_ms_ = 150UL * 1000UL;
    // Re-run startup exchange (see request_reinit_()).
    bool reinit_requested_ = false;
    uint32_t reinit_requested_millis_ = 0;
    bool reinit_echo_type_a_ = false;
    bool reinit_echo_type_b_ = false;
    // Resend the commanded state this long after the unit's capabilities frame: the rest
    // of the dump takes ~35 s, and the settings that held came 15-55 s after its start.
    static const uint32_t reinit_send_delay_ms_ = 20UL * 1000UL;
    // Give up waiting for the unit's dump after this long if the unit is talking.
    static const uint32_t reinit_timeout_ms_ = 90UL * 1000UL;

    uint8_t vane_position_[4] = {0,0,0,0};
    uint8_t fan_speed_[4] = {0,0,0,0};
    uint8_t overheating_ = 0;

    // Installer setting 27 (over cooling) to write, or -1 to echo the unit's value. If the
    // unit doesn't take it, give up after a few attempts rather than resend forever.
    int8_t overcooling_target_ = -1;
    uint8_t overcooling_write_attempts_ = 0;

    // Installer setting 35 (fan in cooling thermal off: 0 = fan low, 1 = fan off,
    // 2 = fan setting) to write, or -1 to echo the unit's value. Same give-up rule.
    int8_t cooling_thermal_off_fan_target_ = -1;
    uint8_t cooling_thermal_off_fan_write_attempts_ = 0;

    // Installer setting 46 (continuous fan: 0 = off, 1 = on) to write, or -1 to leave the
    // unit alone. It lives in the 0xCE.10 frame, which the unit sends only in its settings
    // dump, so a write goes out as an 0xAE.10 copy of that frame with one bit changed
    // and is confirmed by the next dump. Same give-up rule.
    int8_t continuous_fan_target_ = -1;
    uint8_t continuous_fan_write_attempts_ = 0;

    // Fan values 5 (low-medium) and 6 (medium-high) have no standard HA fan
    // mode. They are shown as the next lower standard mode, and the raw value
    // is kept here so that our next status message sends it back unchanged
    // instead of overwriting a speed picked at the wall remote. 0xFF = none.
    uint8_t unit_fan_raw_ = 0xFF;
    climate::ClimateFanMode unit_fan_mapped_ = climate::CLIMATE_FAN_MEDIUM;

    optional<uint32_t> sleep_timer_target_millis_{};
    bool active_reservation_ = false;

    // Status-frame byte 3 bit 0, "external ventilation is on": -1 = echo the unit's value
    // (default), 0 = send clear, 1 = send set. Under installer setting 38 (fan interlocked
    // with ventilation) the unit may run its blower while this is set.
    int8_t external_ventilation_ = -1;
    bool ignore_callbacks_ = false;

    // The unit's own view from its last status frame (unit_blower_running).
    climate::ClimateMode unit_mode_ = climate::CLIMATE_MODE_OFF;
    bool unit_compressor_on_ = false;
    bool unit_preheat_ = false;
    bool unit_defrost_ = false;
    uint8_t unit_error_ = 0;
    uint32_t unit_view_millis_ = 0;
    // Booted with an assist stored (setup): see process_status_message.
    bool boot_from_assist_ = false;
    static const uint32_t boot_assist_window_ms_ = 5UL * 60UL * 1000UL;

    // Dehumidifier assist (set_assist). Persisted with the intent it is holding, because
    // the climate's own restore saves the displayed FAN_ONLY state.
    bool assist_active_ = false;
    struct AssistStore {
        uint8_t active;
        uint8_t mode;
        uint8_t has_fan;
        uint8_t fan;
        float target;
    };
    ESPPreferenceObject assist_pref_;

    // What the board sends the unit (and adopts from it): COOL, HEAT, FAN_ONLY, OFF...
    // this->mode is what HA sees. Without the comfort range they are the same; with it,
    // HA sees HEAT_COOL / OFF and this is the side the board has armed.
    climate::ClimateMode wire_mode_ = climate::CLIMATE_MODE_OFF;
    // The setpoint sent to the unit. Not this->target_temperature: ESPHome keeps that in a
    // union with target_temperature_low, so on a comfort-range zone writing it overwrote the
    // heat end (armed COOL → heat = cool; 2026-11-23 rollout). Mirrored into
    // target_temperature at publish for single-setpoint zones only.
    float wire_target_ = 20;

    // Comfort range (set_comfort_range). HA's two setpoints are target_temperature_low
    // (heat) and target_temperature_high (cool); the unit holds one mode and one setpoint,
    // so the board keeps it armed on the side the room is likely to hit next:
    //   - arming, only while the unit is idle: room above the midpoint + 0.5 °C -> COOL at
    //     the cool setpoint, below the midpoint - 0.5 °C -> HEAT at the heat setpoint,
    //     in between -> keep the armed side; an armed side is held >= 1 h;
    //   - wrong-side catch: the room past the far setpoint for 15 min switches sides even
    //     inside the hold. If the unit is running, a switch also needs 60 min in the
    //     current mode and one running changeover per 4 h at most, unless the room is more
    //     than 1 °C past the setpoint.
    // An idle mode switch costs nothing on these units (Z6 test 2026-11-23: only the
    // preheat flag toggles), which is why preheat alone doesn't count as running.
    bool range_enabled_ = false;
    bool range_on_ = false;
    climate::ClimateMode armed_mode_ = climate::CLIMATE_MODE_COOL;
    uint32_t armed_since_ms_ = 0;          // 0 = no hold (boot, or turned on)
    uint32_t wire_mode_since_ms_ = 0;
    uint32_t wrong_side_since_ms_ = 0;
    uint32_t last_running_changeover_ms_ = 0;
    bool have_running_changeover_ = false;
    static constexpr float range_min_band_ = 1.0f;
    static constexpr float range_neutral_half_ = 0.5f;
    static const uint32_t range_hold_ms_ = 60UL * 60UL * 1000UL;
    static const uint32_t range_wrong_side_ms_ = 15UL * 60UL * 1000UL;
    static const uint32_t range_running_min_ms_ = 60UL * 60UL * 1000UL;
    static const uint32_t range_running_gap_ms_ = 4UL * 60UL * 60UL * 1000UL;
    static constexpr float range_comfort_override_ = 1.0f;
    struct RangeStore {
        uint8_t armed;
    };
    ESPPreferenceObject range_pref_;

    uint32_t NVS_STORAGE_VERSION = 2843654U; // Change version if the NVSStorage struct changes
    struct NVSStorage {
        uint8_t capabilities_message[13] = {};
    };
    NVSStorage nvs_storage_;

    const bool fahrenheit_;

    // Whether a message came from the HVAC unit, a master controller, or a slave controller.
    enum class MessageSender : uint8_t { Unit, Master, Slave };
    // Set if this controller is configured as slave controller.
    const bool slave_;

    enum class LgCapability {
        FAN_AUTO,
        FAN_SLOW,
        FAN_LOW,
        FAN_LOW_MEDIUM,
        FAN_MEDIUM,
        FAN_MEDIUM_HIGH,
        FAN_HIGH,
        FAN_POWER,
        MODE_HEATING,
        MODE_FAN,
        MODE_AUTO,
        MODE_DEHUMIDIFY,
        VERTICAL_SWING,
        HORIZONTAL_SWING,
    };

    bool parse_capability(LgCapability capability) {
        switch (capability) {
            case LgCapability::FAN_AUTO:
                return (nvs_storage_.capabilities_message[3] & 0x01) != 0;
            case LgCapability::FAN_SLOW:
                return (nvs_storage_.capabilities_message[3] & 0x20) != 0;
            case LgCapability::FAN_LOW:
                return (nvs_storage_.capabilities_message[3] & 0x10) != 0;
            case LgCapability::FAN_LOW_MEDIUM:
                return (nvs_storage_.capabilities_message[6] & 0x08) != 0;
            case LgCapability::FAN_MEDIUM:
                return (nvs_storage_.capabilities_message[3] & 0x08) != 0;
            case LgCapability::FAN_MEDIUM_HIGH:
                return (nvs_storage_.capabilities_message[6] & 0x10) != 0;
            case LgCapability::FAN_HIGH:
                return true;
            case LgCapability::FAN_POWER:
                return (nvs_storage_.capabilities_message[3] & 0x02) != 0;
            case LgCapability::MODE_HEATING:
                return (nvs_storage_.capabilities_message[2] & 0x40) != 0;
            case LgCapability::MODE_FAN:
                return (nvs_storage_.capabilities_message[2] & 0x80) != 0;
            case LgCapability::MODE_AUTO:
                return (nvs_storage_.capabilities_message[2] & 0x08) != 0;
            case LgCapability::MODE_DEHUMIDIFY:
                return (nvs_storage_.capabilities_message[2] & 0x80) != 0;
            case LgCapability::VERTICAL_SWING:
                return (nvs_storage_.capabilities_message[1] & 0x80) != 0;
            case LgCapability::HORIZONTAL_SWING:
                return (nvs_storage_.capabilities_message[1] & 0x40) != 0;
        }
        return false;
    }

    void configure_capabilities() {
        // Default traits
        climate::ClimateModeMask device_modes;
        device_modes.insert(climate::CLIMATE_MODE_OFF);
        device_modes.insert(climate::CLIMATE_MODE_COOL);
        device_modes.insert(climate::CLIMATE_MODE_HEAT);
        device_modes.insert(climate::CLIMATE_MODE_DRY);
        device_modes.insert(climate::CLIMATE_MODE_FAN_ONLY);
        device_modes.insert(climate::CLIMATE_MODE_HEAT_COOL);
        
        climate::ClimateFanModeMask fan_modes;
        fan_modes.insert(climate::CLIMATE_FAN_LOW);
        fan_modes.insert(climate::CLIMATE_FAN_MEDIUM);
        fan_modes.insert(climate::CLIMATE_FAN_HIGH);
        fan_modes.insert(climate::CLIMATE_FAN_AUTO);
        fan_modes.insert(climate::CLIMATE_FAN_FOCUS);
        
        climate::ClimateSwingModeMask swing_modes;
        swing_modes.insert(climate::CLIMATE_SWING_OFF);
        swing_modes.insert(climate::CLIMATE_SWING_BOTH);
        swing_modes.insert(climate::CLIMATE_SWING_VERTICAL);
        swing_modes.insert(climate::CLIMATE_SWING_HORIZONTAL);

        supported_traits_.set_supported_modes(device_modes);
        supported_traits_.set_supported_fan_modes(fan_modes);
        supported_traits_.set_supported_swing_modes(swing_modes);
        supported_traits_.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE | climate::CLIMATE_SUPPORTS_ACTION);
        supported_traits_.set_visual_min_temperature(MIN_TEMP_SETPOINT);
        supported_traits_.set_visual_max_temperature(MAX_TEMP_SETPOINT);
        supported_traits_.set_visual_current_temperature_step(fahrenheit_ ? 1 : 0.5);
        supported_traits_.set_visual_target_temperature_step(fahrenheit_ ? 1 : 0.5);

        // Only override defaults if the capabilities are known
        if (nvs_storage_.capabilities_message[0] != 0) {
            // Configure the climate traits
            climate::ClimateModeMask override_device_modes;
            override_device_modes.insert(climate::CLIMATE_MODE_OFF);
            override_device_modes.insert(climate::CLIMATE_MODE_COOL);
            if (parse_capability(LgCapability::MODE_HEATING))
                override_device_modes.insert(climate::CLIMATE_MODE_HEAT);
            if (parse_capability(LgCapability::MODE_FAN))
                override_device_modes.insert(climate::CLIMATE_MODE_FAN_ONLY);
            if (parse_capability(LgCapability::MODE_AUTO))
                override_device_modes.insert(climate::CLIMATE_MODE_HEAT_COOL);
            if (parse_capability(LgCapability::MODE_DEHUMIDIFY))
                override_device_modes.insert(climate::CLIMATE_MODE_DRY);
            supported_traits_.set_supported_modes(override_device_modes);

            climate::ClimateFanModeMask override_fan_modes;
            if (parse_capability(LgCapability::FAN_AUTO))
                override_fan_modes.insert(climate::CLIMATE_FAN_AUTO);
            if (parse_capability(LgCapability::FAN_SLOW))
                override_fan_modes.insert(climate::CLIMATE_FAN_QUIET);
            if (parse_capability(LgCapability::FAN_LOW))
                override_fan_modes.insert(climate::CLIMATE_FAN_LOW);
            if (parse_capability(LgCapability::FAN_MEDIUM))
                override_fan_modes.insert(climate::CLIMATE_FAN_MEDIUM);
            if (parse_capability(LgCapability::FAN_HIGH))
                override_fan_modes.insert(climate::CLIMATE_FAN_HIGH);
            if (parse_capability(LgCapability::FAN_POWER))
                override_fan_modes.insert(climate::CLIMATE_FAN_FOCUS);
            supported_traits_.set_supported_fan_modes(override_fan_modes);

            // A unit with no vanes (our ducted units) advertises no swing at all, so HA
            // shows no swing control or attribute. Empty mask = no swing support.
            climate::ClimateSwingModeMask override_swing_modes;
            if (unit_has_swing_())
                override_swing_modes.insert(climate::CLIMATE_SWING_OFF);
            if (parse_capability(LgCapability::VERTICAL_SWING) && parse_capability(LgCapability::HORIZONTAL_SWING))
                override_swing_modes.insert(climate::CLIMATE_SWING_BOTH);
            if (parse_capability(LgCapability::VERTICAL_SWING))
                override_swing_modes.insert(climate::CLIMATE_SWING_VERTICAL);
            if (parse_capability(LgCapability::HORIZONTAL_SWING))
                override_swing_modes.insert(climate::CLIMATE_SWING_HORIZONTAL);
            supported_traits_.set_supported_swing_modes(override_swing_modes);
            if (!unit_has_swing_())
                this->swing_mode = climate::CLIMATE_SWING_OFF;
        }
        apply_range_traits_();
    }

    // Comfort range: HA gets On (HEAT_COOL) / Off and two setpoints. FAN_ONLY, DRY and
    // single COOL / HEAT are internal (the board's armed side, the dehumidifier assist).
    void apply_range_traits_() {
        if (!range_enabled_) {
            return;
        }
        climate::ClimateModeMask modes;
        modes.insert(climate::CLIMATE_MODE_OFF);
        modes.insert(climate::CLIMATE_MODE_HEAT_COOL);
        supported_traits_.set_supported_modes(modes);
        supported_traits_.add_feature_flags(climate::CLIMATE_SUPPORTS_TWO_POINT_TARGET_TEMPERATURE);
    }

    // True unless the capabilities are known and the unit reports neither swing axis.
    bool unit_has_swing_() {
        if (nvs_storage_.capabilities_message[0] == 0)
            return true;
        return parse_capability(LgCapability::VERTICAL_SWING) ||
               parse_capability(LgCapability::HORIZONTAL_SWING);
    }

public:
    // Request (or release) "external ventilation is on" in our status frames.
    void set_external_ventilation(bool on) {
        ESP_LOGI(TAG, "External ventilation bit: %s", on ? "set" : "clear");
        external_ventilation_ = on ? 1 : 0;
        user_changed_settings_ = true;
        pending_status_change_ = true;
    }
    // Dehumidifier assist. While on, the unit runs FAN_ONLY at LOW so a duct dehumidifier
    // has airflow at thermal-off, but the commanded state the board holds (the "intent":
    // what HA, the wall controller or the unit last set) is kept. Turning it off restores
    // the intent. The caller (the zone package) decides when; the component keeps the
    // intent straight:
    //   - an HA mode or fan command, or a mode/power change from the wall or the unit,
    //     ends the assist and becomes the new intent (remember_intended_ ends it);
    //   - an HA or wall setpoint change during the assist updates only the intended
    //     setpoint, and the assist stays on;
    //   - a unit-reset reassert or startup re-send restores the intent and ends it;
    //   - it persists across a reboot, so the board comes back with the intent, not
    //     FAN_ONLY.
    void set_assist(bool on) {
        if (on == assist_active_) {
            return;
        }
        if (on) {
            if (!have_intended_) {
                remember_intended_();
            }
            assist_active_ = true;
            wire_mode_ = climate::CLIMATE_MODE_FAN_ONLY;
            this->fan_mode = climate::CLIMATE_FAN_LOW;
            wire_target_ = intended_target_;
            this->action = climate::CLIMATE_ACTION_FAN;
            ESP_LOGI(TAG, "Dehumidifier assist on: FAN_ONLY / LOW (holding intent mode %u)",
                     unsigned(intended_mode_));
        } else {
            assist_active_ = false;
            restore_intended_to_state_();
            ESP_LOGI(TAG, "Dehumidifier assist off: restoring mode %u", unsigned(wire_mode_));
        }
        save_assist_();
        unit_fan_raw_ = 0xFF;
        operation_mode_changed_ = true;
        user_changed_settings_ = true;
        pending_status_change_ = true;
        this->publish_state();
    }
    bool is_assist_active() const { return assist_active_; }

    // Heat stall nudge: cap the room temperature transmitted to the unit at cap_c (°C) so
    // a unit stalled on a low compressor step sees a bigger heating error. It is a lease:
    // the caller re-sends it at least every 60 s for as long as it wants the cap, and it
    // lapses on its own otherwise. Applied only while the board drives the unit in HEAT
    // (never COOL, FAN_ONLY or the assist), only on the wire: HA's current_temperature
    // and the comfort range's arming keep the true room temperature. Reaches the unit
    // with the next status frame (at most 20 s).
    void set_wire_temp_cap(float cap_c) {
        if (std::isnan(cap_c)) {
            clear_wire_temp_cap();
            return;
        }
        wire_temp_cap_c_ = cap_c;
        wire_temp_cap_ms_ = millis();
    }
    void clear_wire_temp_cap() {
        wire_temp_cap_c_ = NAN;
        wire_temp_cap_ms_ = 0;
    }
    // Heat stall nudge, restart method: floor the room temperature transmitted to the unit
    // at floor_c (°C) so the unit sees the room above its setpoint and stops (thermo-off);
    // clearing it (with a cap set) makes it restart into a big error. A lease like the cap;
    // HEAT only, wire only. Applied after the cap if both are set.
    void set_wire_temp_floor(float floor_c) {
        if (std::isnan(floor_c)) {
            clear_wire_temp_floor();
            return;
        }
        wire_temp_floor_c_ = floor_c;
        wire_temp_floor_ms_ = millis();
    }
    void clear_wire_temp_floor() {
        wire_temp_floor_c_ = NAN;
        wire_temp_floor_ms_ = 0;
    }
    bool wire_temp_floor_active() const {
        return wire_temp_floor_ms_ != 0 && !std::isnan(wire_temp_floor_c_) &&
               millis() - wire_temp_floor_ms_ < wire_temp_cap_lease_ms_ &&
               wire_mode_ == climate::CLIMATE_MODE_HEAT;
    }
    // True while the cap would apply to the next status frame (set, lease fresh, HEAT).
    bool wire_temp_cap_active() const {
        return wire_temp_cap_ms_ != 0 && !std::isnan(wire_temp_cap_c_) &&
               millis() - wire_temp_cap_ms_ < wire_temp_cap_lease_ms_ &&
               wire_mode_ == climate::CLIMATE_MODE_HEAT;
    }
    // The room temperature in the last status frame, °C (after any cap and the 0.5 °C
    // rounding): what the unit was actually told. NAN before the first frame and while
    // the unit uses its own thermistor.
    float last_wire_room_temp() const { return last_wire_room_temp_; }

    // Heat stall nudge, setpoint method: raise the setpoint transmitted to the unit by
    // bump_c (°C, > 0) so a unit stalled on a low compressor step sees a setpoint change
    // and a bigger heating error. HA's setpoints, get_intended_target() and the comfort
    // range keep the real value. A lease, as set_wire_temp_cap: re-send at least every
    // 60 s. Applied only while the board drives the unit in HEAT outside the dehumidifier
    // assist. Starting, ending (including a lapsed lease) or changing it sends a status
    // frame with the changed flag.
    void set_wire_target_bump(float bump_c) {
        if (std::isnan(bump_c) || bump_c <= 0) {
            clear_wire_target_bump();
            return;
        }
        wire_target_bump_c_ = bump_c;
        wire_target_bump_ms_ = millis();
        sync_wire_target_bump_();
    }
    void clear_wire_target_bump() {
        wire_target_bump_c_ = 0;
        wire_target_bump_ms_ = 0;
        sync_wire_target_bump_();
    }
    // The bump the status frames carry now, °C (0 = none).
    float wire_target_bump_applied() const { return wire_target_bump_applied_c_; }

    // From the unit's last status frame (not the optimistic commanded state). The indoor
    // blower runs in FAN_ONLY, and with the compressor on in any other mode except during
    // hot-start preheat and defrost, which hold it off. A unit reporting an error is not
    // trusted to be moving air. False until the unit has sent a status frame.
    bool unit_blower_running() const {
        if (unit_view_millis_ == 0 || unit_error_ != 0 ||
            unit_mode_ == climate::CLIMATE_MODE_OFF) {
            return false;
        }
        if (unit_mode_ == climate::CLIMATE_MODE_FAN_ONLY) {
            return true;
        }
        return unit_compressor_on_ && !unit_preheat_ && !unit_defrost_;
    }
    bool unit_compressor_on() const {
        return unit_view_millis_ != 0 && unit_mode_ != climate::CLIMATE_MODE_OFF &&
               unit_compressor_on_;
    }
    bool unit_reports_fan_only() const {
        return unit_view_millis_ != 0 && unit_mode_ == climate::CLIMATE_MODE_FAN_ONLY;
    }
    climate::ClimateMode get_intended_mode() const {
        return have_intended_ ? intended_mode_ : wire_mode_;
    }
    bool wire_target_bump_wanted_() const {
        return wire_target_bump_ms_ != 0 && wire_target_bump_c_ > 0 &&
               millis() - wire_target_bump_ms_ < wire_target_bump_lease_ms_ &&
               wire_mode_ == climate::CLIMATE_MODE_HEAT && !assist_active_;
    }
    // Bring the applied bump in line with the lease; a change is sent as a user change.
    void sync_wire_target_bump_() {
        float want = wire_target_bump_wanted_() ? wire_target_bump_c_ : 0;
        if (float_equal(want, wire_target_bump_applied_c_)) {
            return;
        }
        ESP_LOGI(TAG, "heat nudge: wire setpoint bump %.1f -> %.1f C (setpoint %.1f C)",
                 wire_target_bump_applied_c_, want, wire_target_);
        wire_target_bump_applied_c_ = want;
        user_changed_settings_ = true;
        pending_status_change_ = true;
    }
    // The setpoint the status frames carry: wire_target_ plus any applied bump.
    float effective_wire_target_() const {
        return wire_target_ + wire_target_bump_applied_c_;
    }

    float get_intended_target() const {
        return have_intended_ ? intended_target_ : wire_target_;
    }
    // The mode HA should save and restore (the door shutoff's "Intended Mode"): with the
    // comfort range, On (HEAT_COOL) or OFF; otherwise the intended unit mode.
    climate::ClimateMode get_saved_mode() const {
        if (range_enabled_) {
            return range_on_ ? climate::CLIMATE_MODE_HEAT_COOL : climate::CLIMATE_MODE_OFF;
        }
        return get_intended_mode();
    }
    bool is_comfort_range() const { return range_enabled_; }
    // The side the board has the unit armed on (COOL / HEAT), or OFF.
    climate::ClimateMode get_armed_mode() const {
        return (range_enabled_ && range_on_) ? armed_mode_ : climate::CLIMATE_MODE_OFF;
    }
    void set_comfort_range(bool value) { range_enabled_ = value; }

    // Every publish goes through here: HA's mode is derived from the board's state.
    void publish_state() {
        if (range_enabled_) {
            this->mode = range_on_ ? climate::CLIMATE_MODE_HEAT_COOL : climate::CLIMATE_MODE_OFF;
        } else {
            this->mode = wire_mode_;
            this->target_temperature = wire_target_;
        }
        climate::Climate::publish_state();
    }
    void set_overcooling_target(int value) {
        overcooling_target_ = value;
    }
    void set_cooling_thermal_off_fan_target(int value) {
        cooling_thermal_off_fan_target_ = value;
    }
    void set_continuous_fan_target(int value) {
        continuous_fan_target_ = value;
    }
    void set_reassert_after_unit_reset(bool value) { reassert_after_unit_reset_ = value; }
    void set_unit_reset_reasserts_sensor(sensor::Sensor* s) { unit_reset_reasserts_ = s; }
    void set_unit_restarts_sensor(sensor::Sensor* s) { unit_restarts_sensor_ = s; }
    void set_reported_fan_speed_sensor(sensor::Sensor* s) { reported_fan_speed_ = s; }
    void set_filter_hours_left_sensor(sensor::Sensor* s) { filter_hours_left_ = s; }
    void set_last_unit_change_text_sensor(text_sensor::TextSensor* s) { last_unit_change_ = s; }
    void add_on_wall_controller_change_callback(std::function<void(const std::string&)>&& cb) {
        wall_controller_change_callback_.add(std::move(cb));
    }
    void set_temperature_control_step_sensor(sensor::Sensor* s) { temperature_control_step_ = s; }
    void set_static_pressure_step_sensor(sensor::Sensor* s) { static_pressure_step_ = s; }
    void set_continuous_fan_sensor(sensor::Sensor* s) { continuous_fan_ = s; }
    void set_temperature_based_fan_auto_sensor(sensor::Sensor* s) { temperature_based_fan_auto_ = s; }
    void set_advanced_settings_raw_text_sensor(text_sensor::TextSensor* s) { advanced_settings_raw_ = s; }
    void set_extended_settings_raw_text_sensor(text_sensor::TextSensor* s) { extended_settings_raw_ = s; }
    void set_installer_settings_raw_text_sensor(text_sensor::TextSensor* s) { installer_settings_raw_ = s; }
    void set_capabilities_raw_text_sensor(text_sensor::TextSensor* s) { capabilities_raw_ = s; }

    LgController(InternalGPIOPin* rx_pin,
                 sensor::Sensor* temperature_sensor,
                 LgSelect* vane_select_1,
                 LgSelect* vane_select_2,
                 LgSelect* vane_select_3,
                 LgSelect* vane_select_4,
                 LgSelect* overheating_select,
                 LgNumber* fan_speed_slow,
                 LgNumber* fan_speed_low,
                 LgNumber* fan_speed_medium,
                 LgNumber* fan_speed_high,
                 LgNumber* sleep_timer,
                 sensor::Sensor* error_code,
                 sensor::Sensor* pipe_temp_in,
                 sensor::Sensor* pipe_temp_mid,
                 sensor::Sensor* pipe_temp_out,
                 sensor::Sensor* power_consumption,
                 sensor::Sensor* current_power,
                 sensor::Sensor* humidity,
                 sensor::Sensor* fan_operation_time,
                 sensor::Sensor* indoor_unit_operation_time,
                 sensor::Sensor* precise_room_temperature,
                 sensor::Sensor* overcooling,
                 sensor::Sensor* cooling_thermal_off_fan,
                 binary_sensor::BinarySensor* defrost,
                 binary_sensor::BinarySensor* preheat,
                 binary_sensor::BinarySensor* outdoor,
                 binary_sensor::BinarySensor* auto_dry_active,
                 LgSwitch* purifier,
                 LgSwitch* internal_thermistor,
                 LgSwitch* auto_dry,
                 bool fahrenheit, bool is_slave_controller)
      : rx_pin_(*rx_pin),
        temperature_sensor_(temperature_sensor),
        vane_select_1_(*vane_select_1),
        vane_select_2_(*vane_select_2),
        vane_select_3_(*vane_select_3),
        vane_select_4_(*vane_select_4),
        overheating_select_(*overheating_select),
        fan_speed_slow_(*fan_speed_slow),
        fan_speed_low_(*fan_speed_low),
        fan_speed_medium_(*fan_speed_medium),
        fan_speed_high_(*fan_speed_high),
        sleep_timer_(*sleep_timer),
        error_code_(*error_code),
        pipe_temp_in_(*pipe_temp_in),
        pipe_temp_mid_(*pipe_temp_mid),
        pipe_temp_out_(*pipe_temp_out),
        power_consumption_(power_consumption),
        current_power_(current_power),
        humidity_(humidity),
        fan_operation_time_(fan_operation_time),
        indoor_unit_operation_time_(indoor_unit_operation_time),
        precise_room_temperature_(precise_room_temperature),
        overcooling_(overcooling),
        cooling_thermal_off_fan_(cooling_thermal_off_fan),
        defrost_(*defrost),
        preheat_(*preheat),
        outdoor_(*outdoor),
        auto_dry_active_(*auto_dry_active),
        purifier_(*purifier),
        internal_thermistor_(*internal_thermistor),
        auto_dry_(*auto_dry),
        fahrenheit_(fahrenheit),
        slave_(is_slave_controller)
    {
        vane_select_1_.add_on_state_callback([this](size_t index) {
            set_vane_position(1, index);
        });
        vane_select_2_.add_on_state_callback([this](size_t index) {
            set_vane_position(2, index);
        });
        vane_select_3_.add_on_state_callback([this](size_t index) {
            set_vane_position(3, index);
        });
        vane_select_4_.add_on_state_callback([this](size_t index) {
            set_vane_position(4, index);
        });
        overheating_select_.add_on_state_callback([this](size_t index) {
            set_overheating(index);
        });

        fan_speed_slow_.add_on_state_callback([this](float v) {
            set_fan_speed(0, v);
        });
        fan_speed_low_.add_on_state_callback([this](float v) {
            set_fan_speed(1, v);
        });
        fan_speed_medium_.add_on_state_callback([this](float v) {
            set_fan_speed(2, v);
        });
        fan_speed_high_.add_on_state_callback([this](float v) {
            set_fan_speed(3, v);
        });
        sleep_timer_.add_on_state_callback([this](float v) {
            set_sleep_timer(v);
        });

        purifier_.add_on_state_callback([this](bool) {
            if (ignore_callbacks_) {
                return;
            }
            user_changed_settings_ = true;
            pending_status_change_ = true;
        });
        internal_thermistor_.add_on_state_callback([this](bool) {
            if (ignore_callbacks_) {
                return;
            }
            user_changed_settings_ = true;
            pending_status_change_ = true;
        });
        auto_dry_.add_on_state_callback([this](bool) {
            if (ignore_callbacks_) {
                return;
            }
            pending_type_a_settings_change_ = true;
        });
    }

    float get_setup_priority() const override {
        return esphome::setup_priority::BUS;
    }

    // Return the value after a roundtrip through the LG system so we
    // store the value we expect to hear back.
    float get_roundtrip_target_temperature(float target) {
        if (fahrenheit_) {
            target = TempConversion::lgcelsius_to_celsius
                (TempConversion::celsius_to_lgcelsius(target));
        } else {
            target = round(target * 2) / 2;
        }
        return target;
    }

    void setup() override {
        // Load our custom NVS storage to get the capabilities message
        ESPPreferenceObject pref = global_preferences->make_preference<NVSStorage>(this->get_object_id_hash() ^ NVS_STORAGE_VERSION);
        pref.load(&nvs_storage_);

        assist_pref_ = global_preferences->make_preference<AssistStore>(
            this->get_object_id_hash() ^ 0x41535354U);  // "ASST"
        AssistStore assist{};
        bool had_assist = assist_pref_.load(&assist) && assist.active;

        range_pref_ = global_preferences->make_preference<RangeStore>(
            this->get_object_id_hash() ^ 0x524E4745U);  // "RNGE"
        RangeStore range_store{};
        bool have_range_store = range_enabled_ && range_pref_.load(&range_store);

        // The restore only applies a mode the traits offer, so set them up first. With the
        // comfort range, offer every unit mode for now so a single-setpoint state saved
        // before the range existed (COOL / HEAT) still restores and can be migrated;
        // configure_capabilities() below narrows them to On / Off.
        configure_capabilities();
        if (range_enabled_) {
            climate::ClimateModeMask all_modes;
            all_modes.insert(climate::CLIMATE_MODE_OFF);
            all_modes.insert(climate::CLIMATE_MODE_COOL);
            all_modes.insert(climate::CLIMATE_MODE_HEAT);
            all_modes.insert(climate::CLIMATE_MODE_DRY);
            all_modes.insert(climate::CLIMATE_MODE_FAN_ONLY);
            all_modes.insert(climate::CLIMATE_MODE_HEAT_COOL);
            supported_traits_.set_supported_modes(all_modes);
        }

        auto restore = this->restore_state_();
        if (restore.has_value()) {
            restore->apply(this);
            if (range_enabled_) {
                restore_range_(have_range_store ? range_store.armed : 0);
            } else {
                wire_mode_ = this->mode;
                wire_target_ = this->target_temperature;
            }
            if (had_assist) {
                // Rebooted mid-assist: the restored state is the FAN_ONLY we displayed.
                // Come back with the intent; the package re-enters the assist if needed.
                wire_mode_ = static_cast<climate::ClimateMode>(assist.mode);
                if (range_enabled_ && (wire_mode_ == climate::CLIMATE_MODE_COOL ||
                                       wire_mode_ == climate::CLIMATE_MODE_HEAT)) {
                    armed_mode_ = wire_mode_;
                }
                wire_target_ = assist.target;
                if (assist.has_fan) {
                    this->fan_mode = static_cast<climate::ClimateFanMode>(assist.fan);
                }
                ESP_LOGW(TAG, "rebooted during dehumidifier assist; restoring mode %u",
                         unsigned(assist.mode));
            }
            wire_target_ = get_roundtrip_target_temperature
                (wire_target_);
            remember_intended_();
            if (had_assist) {
                save_assist_();  // clears the stored flag
                // The unit is still running the FAN_ONLY we left it in, and ignores our
                // commands until its startup exchange; meanwhile its reports would be adopted
                // as the intent (Z3, Z6 2026-11-07). See process_status_message.
                boot_from_assist_ = true;
                user_changed_settings_ = true;
                operation_mode_changed_ = true;
            }
        } else {
            wire_mode_ = climate::CLIMATE_MODE_OFF;
            wire_target_ = 20;
            this->target_temperature_low = 19.5;
            this->target_temperature_high = 23.0;
            range_on_ = false;
            this->fan_mode = climate::CLIMATE_FAN_MEDIUM;
            this->swing_mode = climate::CLIMATE_SWING_OFF;
            configure_capabilities();
            this->publish_state();
        }

        internal_thermistor_.restore_and_set_mode(esphome::switch_::SWITCH_RESTORE_DEFAULT_OFF);

        // Counters start from a real 0, not unknown.
        if (unit_reset_reasserts_ != nullptr) {
            unit_reset_reasserts_->publish_state(0);
        }
        if (unit_restarts_sensor_ != nullptr) {
            unit_restarts_sensor_->publish_state(0);
        }

        sleep_timer_.publish_state(0);

        // Configure climate traits and entities based on the capabilities message (if available)
        configure_capabilities();

        // The unit sends 0xC9 only in the startup exchange, so start from the copy kept in
        // NVS; process_capabilities_message() republishes if the unit's frame differs.
        if (nvs_storage_.capabilities_message[0] != 0) {
            publish_if_changed_(capabilities_raw_, format_frame_(nvs_storage_.capabilities_message));
        }

        while (UARTDevice::available() > 0) {
            uint8_t b;
            UARTDevice::read_byte(&b);
        }
        pending_status_change_ = true;

        // Call `update` every 6 seconds, but first wait 10 seconds.
        set_timeout("initial_send", 10000, [this]() {
            set_interval("update", 6000, [this]() { update(); });
        });
    }

    // Process changes from HA.
    void control(const climate::ClimateCall &call) override {
        if (range_enabled_) {
            control_range_(call);
            return;
        }
        if (assist_active_) {
            if (!call.get_mode().has_value() && !call.get_fan_mode().has_value()) {
                // Setpoint (or swing) only: a new intended setpoint; the assist stays on.
                if (call.get_target_temperature().has_value()) {
                    intended_target_ = get_roundtrip_target_temperature
                        (*call.get_target_temperature());
                    wire_target_ = intended_target_;
                    save_assist_();
                }
                if (call.get_swing_mode().has_value()) {
                    set_swing_mode(*call.get_swing_mode());
                }
                this->user_changed_settings_ = true;
                this->pending_status_change_ = true;
                this->publish_state();
                return;
            }
            // A mode or fan command ends the assist: apply it to the intent, not to the
            // FAN_ONLY / LOW we are displaying (remember_intended_ below clears the flag).
            ESP_LOGI(TAG, "HA command during dehumidifier assist: ending it");
            restore_intended_to_state_();
        }
        if (call.get_mode().has_value()) {
            wire_mode_ = *call.get_mode();
            operation_mode_changed_ = true;
            if (wire_mode_ == climate::CLIMATE_MODE_OFF) {
                this->action = climate::CLIMATE_ACTION_OFF;
            } else if (wire_mode_ == climate::CLIMATE_MODE_FAN_ONLY) {
                this->action = climate::CLIMATE_ACTION_FAN;
            } else if (this->action == climate::CLIMATE_ACTION_OFF) {
                this->action = climate::CLIMATE_ACTION_IDLE;
            }
        }
        if (call.get_target_temperature().has_value()) {
            wire_target_ = get_roundtrip_target_temperature
                (*call.get_target_temperature());
        }
        if (call.get_fan_mode().has_value()) {
            this->fan_mode = *call.get_fan_mode();
            unit_fan_raw_ = 0xFF;
        }
        if (call.get_swing_mode().has_value()) {
            set_swing_mode(*call.get_swing_mode());
        }
        this->user_changed_settings_ = true;
        this->pending_status_change_ = true;
        remember_intended_();
        // A fresh command from HA re-arms reasserting after a give-up.
        reassert_suspended_ = false;
        reasserts_in_window_ = 0;
        this->publish_state();
    }

    // HA command with the comfort range: On (HEAT_COOL) / Off, the two setpoints, fan.
    void control_range_(const climate::ClimateCall &call) {
        bool mode_cmd = call.get_mode().has_value();
        bool fan_cmd = call.get_fan_mode().has_value();
        bool low_cmd = call.get_target_temperature_low().has_value();
        bool high_cmd = call.get_target_temperature_high().has_value();

        if (low_cmd || high_cmd) {
            float lo = low_cmd ? get_roundtrip_target_temperature(*call.get_target_temperature_low())
                               : this->target_temperature_low;
            float hi = high_cmd ? get_roundtrip_target_temperature(*call.get_target_temperature_high())
                                : this->target_temperature_high;
            // Keep a minimum band: move the end that wasn't set (or the cool end if both were).
            if (hi - lo < range_min_band_) {
                if (low_cmd && !high_cmd) {
                    hi = get_roundtrip_target_temperature(lo + range_min_band_);
                } else {
                    lo = get_roundtrip_target_temperature(hi - range_min_band_);
                }
            }
            this->target_temperature_low = lo;
            this->target_temperature_high = hi;
            ESP_LOGI(TAG, "Comfort range set: heat %.1f / cool %.1f C", lo, hi);
        }

        if (assist_active_ && !mode_cmd && !fan_cmd) {
            // Setpoints only during the assist: update the armed side's setpoint, keep it.
            intended_target_ = armed_setpoint_();
            wire_target_ = intended_target_;
            save_assist_();
            if (call.get_swing_mode().has_value()) {
                set_swing_mode(*call.get_swing_mode());
            }
            user_changed_settings_ = true;
            pending_status_change_ = true;
            this->publish_state();
            return;
        }
        if (assist_active_) {
            ESP_LOGI(TAG, "HA command during dehumidifier assist: ending it");
            restore_intended_to_state_();
        }

        if (mode_cmd) {
            bool on = *call.get_mode() != climate::CLIMATE_MODE_OFF;
            if (on != range_on_) {
                range_on_ = on;
                operation_mode_changed_ = true;
                // Turning on arms the nearer side straight away (no hold).
                armed_since_ms_ = 0;
                wrong_side_since_ms_ = 0;
                if (on) {
                    pick_armed_side_now_();
                }
            }
        }
        if (range_on_) {
            if (wire_mode_ != armed_mode_) {
                wire_mode_ = armed_mode_;
                wire_mode_since_ms_ = millis();
                operation_mode_changed_ = true;
            }
            wire_target_ = armed_setpoint_();
            if (this->action == climate::CLIMATE_ACTION_OFF) {
                this->action = climate::CLIMATE_ACTION_IDLE;
            }
        } else {
            if (wire_mode_ != climate::CLIMATE_MODE_OFF) {
                operation_mode_changed_ = true;
            }
            wire_mode_ = climate::CLIMATE_MODE_OFF;
            this->action = climate::CLIMATE_ACTION_OFF;
        }
        if (fan_cmd) {
            this->fan_mode = *call.get_fan_mode();
            unit_fan_raw_ = 0xFF;
        }
        if (call.get_swing_mode().has_value()) {
            set_swing_mode(*call.get_swing_mode());
        }
        user_changed_settings_ = true;
        pending_status_change_ = true;
        remember_intended_();
        save_range_();
        reassert_suspended_ = false;
        reasserts_in_window_ = 0;
        this->publish_state();
    }

    float armed_setpoint_() const {
        return armed_mode_ == climate::CLIMATE_MODE_HEAT ? this->target_temperature_low
                                                          : this->target_temperature_high;
    }

    // The room temperature the board feeds the unit, in °C, unrounded.
    optional<float> range_room_temp_() const {
        if (temperature_sensor_ == nullptr) {
            return {};
        }
        float t = temperature_sensor_->get_state();
        if (std::isnan(t) || t == 0) {
            return {};
        }
        if (fahrenheit_) {
            t = (t - 32.0f) / 1.8f;
        }
        return t;
    }

    // Nearer setpoint with the neutral zone; keeps the current side inside it.
    climate::ClimateMode nearer_side_(float room, climate::ClimateMode current) const {
        float mid = (this->target_temperature_low + this->target_temperature_high) / 2.0f;
        if (room > mid + range_neutral_half_) {
            return climate::CLIMATE_MODE_COOL;
        }
        if (room < mid - range_neutral_half_) {
            return climate::CLIMATE_MODE_HEAT;
        }
        return current;
    }

    void pick_armed_side_now_() {
        if (auto t = range_room_temp_()) {
            armed_mode_ = nearer_side_(*t, armed_mode_);
        }
    }

    void save_range_() {
        if (!range_enabled_) {
            return;
        }
        RangeStore s{};
        s.armed = uint8_t(armed_mode_);
        range_pref_.save(&s);
    }

    // After the climate restore: the saved range, or a single setpoint saved before the
    // range existed (migrated around it). armed_hint is the saved armed side, 0 if none.
    void restore_range_(uint8_t armed_hint) {
        float lo = this->target_temperature_low;
        float hi = this->target_temperature_high;
        climate::ClimateMode m = this->mode;
        bool valid = !std::isnan(lo) && !std::isnan(hi) && lo >= 10 && lo <= 30 &&
                     hi >= 15 && hi <= 32 && hi - lo >= 0.5f;
        climate::ClimateMode hint = static_cast<climate::ClimateMode>(armed_hint);
        if (valid && (m == climate::CLIMATE_MODE_HEAT_COOL || m == climate::CLIMATE_MODE_OFF)) {
            range_on_ = m == climate::CLIMATE_MODE_HEAT_COOL;
        } else {
            // The old single setpoint shares its bytes with target_temperature_low.
            float t = this->target_temperature_low;
            if (std::isnan(t) || t < 10 || t > 32) {
                t = 22.5f;
            }
            if (m == climate::CLIMATE_MODE_HEAT) {
                lo = t;
                hi = std::max(t + 3.5f, 23.0f);
                hint = climate::CLIMATE_MODE_HEAT;
            } else {
                hi = t;
                lo = std::min(t - 3.0f, 19.5f);
                hint = climate::CLIMATE_MODE_COOL;
            }
            range_on_ = m != climate::CLIMATE_MODE_OFF;
            ESP_LOGW(TAG, "comfort range: migrated a single-setpoint state (mode %u, %.1f C) "
                     "to heat %.1f / cool %.1f, %s", unsigned(m), t, lo, hi,
                     range_on_ ? "on" : "off");
        }
        this->target_temperature_low = get_roundtrip_target_temperature(lo);
        this->target_temperature_high = get_roundtrip_target_temperature(hi);
        armed_mode_ = hint == climate::CLIMATE_MODE_HEAT ? climate::CLIMATE_MODE_HEAT
                                                          : climate::CLIMATE_MODE_COOL;
        wire_mode_ = range_on_ ? armed_mode_ : climate::CLIMATE_MODE_OFF;
        wire_target_ = armed_setpoint_();
        armed_since_ms_ = 0;
    }

    // A wall-controller or unit change the board adopted (now the intent): the range
    // follows it. A setpoint moves the end of the side it was set on; a COOL / HEAT pick
    // becomes the armed side (held); OFF turns the range off.
    void range_adopt_intent_() {
        if (!range_enabled_ || !have_intended_) {
            return;
        }
        climate::ClimateMode m = intended_mode_;
        float t = intended_target_;
        if (m == climate::CLIMATE_MODE_OFF) {
            range_on_ = false;
        } else if (m == climate::CLIMATE_MODE_COOL || m == climate::CLIMATE_MODE_HEAT) {
            range_on_ = true;
            if (m != armed_mode_) {
                armed_mode_ = m;
                armed_since_ms_ = millis();
            }
            if (m == climate::CLIMATE_MODE_HEAT) {
                this->target_temperature_low = t;
                if (this->target_temperature_high - t < range_min_band_) {
                    this->target_temperature_high = get_roundtrip_target_temperature(t + range_min_band_);
                }
            } else {
                this->target_temperature_high = t;
                if (t - this->target_temperature_low < range_min_band_) {
                    this->target_temperature_low = get_roundtrip_target_temperature(t - range_min_band_);
                }
            }
        } else {
            // FAN_ONLY / DRY / LG auto picked at the wall: the unit runs it; the range stays.
            range_on_ = true;
        }
        save_range_();
        ESP_LOGI(TAG, "comfort range follows a wall/unit change: %s, heat %.1f / cool %.1f, armed %s",
                 range_on_ ? "on" : "off", this->target_temperature_low,
                 this->target_temperature_high,
                 armed_mode_ == climate::CLIMATE_MODE_HEAT ? "HEAT" : "COOL");
    }

    // Every update(): keep the unit armed on the right side (see "Comfort range").
    void range_tick_() {
        if (!range_enabled_ || !range_on_ || waiting_for_first_status || is_initializing_) {
            return;
        }
        if (wire_mode_ != climate::CLIMATE_MODE_COOL && wire_mode_ != climate::CLIMATE_MODE_HEAT &&
            !assist_active_) {
            return;  // the wall picked FAN_ONLY / DRY / auto: leave it until HA says otherwise
        }
        auto t = range_room_temp_();
        if (!t.has_value()) {
            return;
        }
        uint32_t now = millis();
        float room = *t;
        float lo = this->target_temperature_low;
        float hi = this->target_temperature_high;
        bool running = unit_compressor_on() || unit_defrost_ || assist_active_;

        bool wrong = (armed_mode_ == climate::CLIMATE_MODE_HEAT && room > hi) ||
                     (armed_mode_ == climate::CLIMATE_MODE_COOL && room < lo);
        if (!wrong) {
            wrong_side_since_ms_ = 0;
        } else if (wrong_side_since_ms_ == 0) {
            wrong_side_since_ms_ = now;
        }
        climate::ClimateMode other = armed_mode_ == climate::CLIMATE_MODE_HEAT
                                         ? climate::CLIMATE_MODE_COOL : climate::CLIMATE_MODE_HEAT;

        if (wrong && now - wrong_side_since_ms_ >= range_wrong_side_ms_) {
            float past = armed_mode_ == climate::CLIMATE_MODE_HEAT ? room - hi : lo - room;
            if (!running) {
                arm_(other, "room past the far setpoint for 15 min", false);
            } else if (past > range_comfort_override_ ||
                       (now - wire_mode_since_ms_ >= range_running_min_ms_ &&
                        (!have_running_changeover_ ||
                         now - last_running_changeover_ms_ >= range_running_gap_ms_))) {
                arm_(other, "room past the far setpoint (running changeover)", true);
            }
            return;
        }
        if (running) {
            return;
        }
        climate::ClimateMode want = nearer_side_(room, armed_mode_);
        if (want != armed_mode_ &&
            (armed_since_ms_ == 0 || now - armed_since_ms_ >= range_hold_ms_)) {
            arm_(want, "nearer setpoint", false);
        }
    }

    void arm_(climate::ClimateMode side, const char* why, bool running_changeover) {
        uint32_t now = millis();
        auto t = range_room_temp_();
        ESP_LOGI(TAG, "comfort range: arming %s (%s; room %.2f, heat %.1f / cool %.1f)",
                 side == climate::CLIMATE_MODE_HEAT ? "HEAT" : "COOL", why,
                 t.has_value() ? *t : NAN, this->target_temperature_low,
                 this->target_temperature_high);
        if (assist_active_) {
            restore_intended_to_state_();
        }
        armed_mode_ = side;
        armed_since_ms_ = now;
        wrong_side_since_ms_ = 0;
        if (running_changeover) {
            have_running_changeover_ = true;
            last_running_changeover_ms_ = now;
        }
        wire_mode_ = side;
        wire_mode_since_ms_ = now;
        wire_target_ = armed_setpoint_();
        if (this->action == climate::CLIMATE_ACTION_OFF) {
            this->action = climate::CLIMATE_ACTION_IDLE;
        }
        operation_mode_changed_ = true;
        user_changed_settings_ = true;
        pending_status_change_ = true;
        remember_intended_();
        save_range_();
        this->publish_state();
    }

    void loop() override {
        uint32_t millis_now = millis();

        // A lapsed lease or a mode change ends the setpoint bump (and resends).
        sync_wire_target_bump_();

        // Track if the RX pin is idle for at least 500 ms to avoid collisions on the bus as much
        // as possible. If there is still a collision, we'll likely both start sending at
        // approximately the same time and the message will hopefully be corrupt (and ignored)
        // anyway. Else the pending_send_/send_buf_ mechanism should catch it and we try again.
        //
        // Note: using digital_read is *much* better for this than using UARTDevice because that
        // interface has significant delays. It has to wait for a full byte to arrive and this
        // takes about 9-10 ms with our slow baud rate. There are also various buffers and
        // timeouts before incoming bytes reach us.
        if (UARTDevice::available() > 0 || !rx_pin_.digital_read()) {
            this->last_line_busy_millis_ = millis_now;
        }

        bool bytes_received = false;
        while (UARTDevice::available() > 0) {
            if (!UARTDevice::read_byte(&recv_buf_[recv_buf_len_])) {
                break;
            }
            bytes_received = true;
            recv_buf_len_++;
            if (recv_buf_len_ == MsgLen) {
                process_message(recv_buf_);
                recv_buf_len_ = 0;
            }
        }

        if (bytes_received) {
            last_recv_millis_ = millis_now;
        }

        if (recv_buf_len_ > 0) {
            // A byte takes about 96 milliseconds to transmit.
            if (millis_now - last_recv_millis_ > 150) {
                ESP_LOGE(TAG, "discarding incomplete data %s",
                         format_hex_pretty(recv_buf_, recv_buf_len_).c_str());
                recv_buf_len_ = 0;
            }
            return;
        }

        // If we did not receive the message we sent last time, try to send it again.
        // Ignore this when we're initializing because the unit then immediately responds by
        // sending a lot of messages and this introduces a delay.
        if (pending_send_ != PendingSendKind::None &&
            (millis_now - last_write_millis_ > 2000)) {
            ESP_LOGE(TAG, "did not receive message we just sent");
            switch (pending_send_) {
                case PendingSendKind::Status:
                    pending_status_change_ = true;
                    break;
                case PendingSendKind::TypeA:
                    pending_type_a_settings_change_ = true;
                    break;
                case PendingSendKind::TypeB:
                    pending_type_b_settings_change_ = true;
                    break;
                case PendingSendKind::TypeE:
                    pending_type_e_settings_change_ = true;
                    break;
                case PendingSendKind::None:
                    ESP_LOGE(TAG, "unreachable");
                    break;
            }
            pending_send_ = PendingSendKind::None;
            return;
        }

        // Send if there's a pending message.
        if (pending_send_ == PendingSendKind::None &&
            (millis_now - last_line_busy_millis_ > 500) &&
            !(slave_ && is_initializing_)) {

            if (pending_type_a_settings_change_) {
                send_type_a_settings_message();
            } else if (pending_type_b_settings_change_) {
                send_type_b_settings_message(/* timed = */ false);
            } else if (pending_type_e_settings_change_) {
                send_type_e_settings_message();
            } else if (pending_type_b_timed_message_) {
                send_type_b_settings_message(/* timed = */ true);
                pending_type_b_timed_message_ = false;
            } else if (pending_status_change_) {
                send_status_message();
            }

        }
    }

    climate::ClimateTraits traits() override {
        return supported_traits_;
    }

private:
    bool set_action_from_status_(bool outdoor_on, bool preheating, bool defrosting, uint8_t temperature_flags) {
        climate::ClimateAction action = climate::CLIMATE_ACTION_IDLE;
        if (wire_mode_ == climate::CLIMATE_MODE_OFF) {
            action = climate::CLIMATE_ACTION_OFF;
        } else if (defrosting) {
            action = climate::CLIMATE_ACTION_DEFROSTING;
        } else if (wire_mode_ == climate::CLIMATE_MODE_FAN_ONLY) {
            action = climate::CLIMATE_ACTION_FAN;
        } else if (!outdoor_on || preheating) {
            action = climate::CLIMATE_ACTION_IDLE;
        } else {
            switch (wire_mode_) {
                case climate::CLIMATE_MODE_COOL:
                    action = climate::CLIMATE_ACTION_COOLING;
                    break;
                case climate::CLIMATE_MODE_DRY:
                    action = climate::CLIMATE_ACTION_DRYING;
                    break;
                case climate::CLIMATE_MODE_HEAT:
                    action = climate::CLIMATE_ACTION_HEATING;
                    break;
                case climate::CLIMATE_MODE_HEAT_COOL:
                    if (temperature_flags & 0x40) {
                        action = climate::CLIMATE_ACTION_COOLING;
                    } else if (temperature_flags & 0x80) {
                        action = climate::CLIMATE_ACTION_HEATING;
                    }
                    break;
                default:
                    break;
            }
        }

        if (this->action == action) {
            return false;
        }
        this->action = action;
        return true;
    }

    // Sets position of vane index (1-4) to position (0-6).
    void set_vane_position(int index, int position) {
        if (index < 1 || index > 4) {
            ESP_LOGE(TAG, "Unexpected vane index: %d", index);
            return;
        }
        if (position < 0 || position > 6) {
            ESP_LOGE(TAG, "Unexpected vane position: %d", position);
            return;
        }
        if (vane_position_[index-1] == position) {
            return;
        }
        ESP_LOGD(TAG, "Setting vane %d position: %d", index, position);
        vane_position_[index-1] = position;
        if (!is_initializing_) {
            pending_type_a_settings_change_ = true;
        }
    }

    // Sets installer setting fan speed index (0-3 for slow-high) to value (0-255), with "0" being the factory default
    void set_fan_speed(int index, int value) {
        if (index < 0 || index > 3) {
            ESP_LOGE(TAG, "Unexpected fan speed index: %d", index);
            return;
        }
        if (value<0 || value>255) {
            ESP_LOGE(TAG, "Unexpected fan speed: %d", value);
            return;
        }

        if (fan_speed_[index] == value) {
            return;
        }

        fan_speed_[index] = value;
        if (!is_initializing_) {
            pending_type_a_settings_change_ = true;
        }
    }

    // Set overheating installer setting 15 to 0-4.
    void set_overheating(int value) {
        if (value < 0 || value > 4) {
            ESP_LOGE(TAG, "Unexpected overheating value: %d", value);
            return;
        }

        if (overheating_ == value) {
            return;
        }

        ESP_LOGD(TAG, "Setting overheating installer setting: %d", value);

        overheating_ = value;
        if (!is_initializing_) {
            pending_type_b_settings_change_ = true;
        }
    }

    void set_sleep_timer(int minutes) {
        if (ignore_callbacks_) {
            return;
        }
        // 0 clears the timer. Accept max 7 hours.
        if (minutes < 0 || minutes > 7 * 60) {
            ESP_LOGE(TAG, "Ignoring invalid sleep timer value: %d minutes", minutes);
            return;
        }
        ESP_LOGD(TAG, "Setting sleep timer: %d minutes", minutes);
        if (minutes > 0) {
            sleep_timer_target_millis_ = millis() + unsigned(minutes) * 60 * 1000;
            active_reservation_ = true;
        } else {
            sleep_timer_target_millis_.reset();
            active_reservation_ = false;
        }
        user_changed_settings_ = true;
        pending_status_change_ = true;
    }

    // apply_cap: the heat-stall-nudge cap (set_wire_temp_cap) is for the wire only;
    // pass false for the true room temperature shown to HA.
    optional<float> get_room_temp(bool apply_cap = true) const {
        if (temperature_sensor_ == nullptr) {
            return {};
        }

        float temp = temperature_sensor_->get_state();
        if (std::isnan(temp) || temp == 0) {
            return {};
        }
        if (fahrenheit_) {
            temp = TempConversion::fahrenheit_to_lgcelsius(temp);
        }
        if (apply_cap && wire_temp_cap_active()) {
            // The cap is in °C, like the setpoint; in Fahrenheit mode it goes through
            // the same LG-Celsius mapping as the setpoint does in send_status_message.
            float cap = wire_temp_cap_c_;
            if (fahrenheit_) {
                cap = TempConversion::celsius_to_lgcelsius(cap);
            }
            temp = std::min(temp, cap);
        }
        if (apply_cap && wire_temp_floor_active()) {
            float floor_c = wire_temp_floor_c_;
            if (fahrenheit_) {
                floor_c = TempConversion::celsius_to_lgcelsius(floor_c);
            }
            temp = std::max(temp, floor_c);
        }
        if (temp < 11) {
            return 11;
        }
        if (temp > 35) {
            return 35;
        }
        // Round to nearest 0.5 degrees.
        return round(temp * 2) / 2;
    }

    optional<uint32_t> get_sleep_timer_minutes() const {
        if (!sleep_timer_target_millis_.has_value()) {
            return {};
        }
        int32_t diff = int32_t(sleep_timer_target_millis_.value() - millis());
        if (diff <= 0) {
            return {};
        }
        uint32_t minutes = uint32_t(diff) / 1000 / 60 + 1;
        return minutes;
    }

    static uint8_t calc_checksum(const uint8_t* buffer) {
        size_t result = 0;
        for (size_t i = 0; i < 12; i++) {
            result += buffer[i];
        }
        return (result & 0xff) ^ 0x55;
    }

    void set_swing_mode(climate::ClimateSwingMode mode) {
        if (this->swing_mode != mode) {
            // If vertical swing is off, send a 0xAA message to restore the vane position.
            if (mode == climate::CLIMATE_SWING_OFF || mode == climate::CLIMATE_SWING_HORIZONTAL) {
                pending_type_a_settings_change_ = true;
            }
        }
        this->swing_mode = mode;
    }

    void send_status_message() {
        // Byte 0: message type.
        send_buf_[0] = slave_ ? 0x28 : 0xA8;

        // Byte 1: changed flag (0x1), power on (0x2), mode (0x1C), fan speed (0x70).
        uint8_t b = 0;
        if (user_changed_settings_) {
            b |= 0x1;

            // Prevent an incoming status message received shortly
            // after sending this outgoing message from immediately
            // taking effect if it is outdated.
            repeated_status_count_ = 0;
            memset(repeated_status_, 0, MsgLen);
        }
        switch (wire_mode_) {
            case climate::CLIMATE_MODE_COOL:
                b |= (0 << 2) | 0x2;
                break;
            case climate::CLIMATE_MODE_DRY:
                b |= (1 << 2) | 0x2;
                break;
            case climate::CLIMATE_MODE_FAN_ONLY:
                b |= (2 << 2) | 0x2;
                break;
            case climate::CLIMATE_MODE_HEAT_COOL:
                b |= (3 << 2) | 0x2;
                break;
            case climate::CLIMATE_MODE_HEAT:
                b |= (4 << 2) | 0x2;
                break;
            case climate::CLIMATE_MODE_OFF:
                // Don't set power-on flag, but preserve previous operation mode.
                b |= (last_recv_status_[1] & 0x1C);
                break;
            default:
                ESP_LOGE(TAG, "unknown operation mode, turning off");
                b |= (2 << 2);
                break;
        }
        
        // Fix: Check if fan_mode has a value before dereferencing
        if (this->fan_mode.has_value() && unit_fan_raw_ != 0xFF &&
            this->fan_mode.value() == unit_fan_mapped_) {
            b |= unit_fan_raw_ << 5;
        } else if (this->fan_mode.has_value()) {
            switch (this->fan_mode.value()) {
                case climate::CLIMATE_FAN_LOW:
                    b |= 0 << 5;
                    break;
                case climate::CLIMATE_FAN_MEDIUM:
                    b |= 1 << 5;
                    break;
                case climate::CLIMATE_FAN_HIGH:
                    b |= 2 << 5;
                    break;
                case climate::CLIMATE_FAN_AUTO:
                    b |= 3 << 5;
                    break;
                case climate::CLIMATE_FAN_QUIET:
                    b |= 4 << 5;
                    break;
                case climate::CLIMATE_FAN_FOCUS:
                    b |= 7 << 5;
                    break;
                default:
                    ESP_LOGE(TAG, "unknown fan mode, using Medium");
                    b |= 1 << 5;
                    break;
            }
        } else {
            // Default to Medium if no fan mode is set
            ESP_LOGD(TAG, "no fan mode set, using Medium as default");
            b |= 1 << 5;
        }
        send_buf_[1] = b;

        // Byte 2: swing mode and purifier/plasma setting. Preserve the other bits.
        b = last_recv_status_[2] & ~(0x4|0x40|0x80);
        if (purifier_.state) {
            b |= 0x4;
        }
        switch (this->swing_mode) {
            case climate::CLIMATE_SWING_OFF:
                break;
            case climate::CLIMATE_SWING_HORIZONTAL:
                b |= 0x40;
                break;
            case climate::CLIMATE_SWING_VERTICAL:
                b |= 0x80;
                break;
            case climate::CLIMATE_SWING_BOTH:
                b |= 0x40 | 0x80;
                break;
            default:
                ESP_LOGE(TAG, "unknown swing mode");
                break;
        }
        send_buf_[2] = b;

        // Byte 3.
        send_buf_[3] = last_recv_status_[3];
        if (active_reservation_) {
            send_buf_[3] |= 0x10;
        } else {
            send_buf_[3] &= ~0x10;
        }
        if (external_ventilation_ == 1) {
            send_buf_[3] |= 0x01;
        } else if (external_ventilation_ == 0) {
            send_buf_[3] &= ~0x01;
        }

        // Byte 4.
        send_buf_[4] = last_recv_status_[4];

        float target = effective_wire_target_();
        if (fahrenheit_) {
            target = TempConversion::celsius_to_lgcelsius(target);
        }
        if (target < MIN_TEMP_SETPOINT) {
            target = MIN_TEMP_SETPOINT;
        } else if (target > MAX_TEMP_SETPOINT) {
            target = MAX_TEMP_SETPOINT;
        }

        // Byte 5. Unchanged except for the low bit which indicates the target temperature has a
        // 0.5 fractional part.
        send_buf_[5] = last_recv_status_[5] & ~0x1;
        if (float_equal(target - uint8_t(target), 0.5)) {
            send_buf_[5] |= 0x1;
        }

        // Byte 6: thermistor setting and target temperature (fractional part in byte 5).
        // Byte 7: room temperature. Preserve the (unknown) upper two bits.
        enum ThermistorSetting { Unit = 0, Controller = 1, TwoTH = 2 };
        ThermistorSetting thermistor =
            internal_thermistor_.state ? ThermistorSetting::Unit : ThermistorSetting::Controller;
        float temp;
        // The true room temperature for HA, without the heat-stall-nudge cap.
        optional<float> ha_room_temp = get_room_temp(false);
        if (auto maybe_temp = get_room_temp()) {
            temp = *maybe_temp;
        } else {
            // Room temperature isn't available. Use the unit's thermistor and send something
            // reasonable.
            thermistor = ThermistorSetting::Unit;
            temp = 20;
        }
        send_buf_[6] = (thermistor << 4) | ((uint8_t(target) - 15) & 0xf);
        send_buf_[7] = (last_recv_status_[7] & 0xC0) | uint8_t((temp - 10) * 2);

        // Bytes 8-10. Initialize bytes 8-9 to 0 to not echo back timer settings set by the AC.
        send_buf_[8] = 0;
        send_buf_[9] = 0;
        send_buf_[10] = last_recv_status_[10];

        if (is_initializing_) {
            // Request settings when controller turns on.
            send_buf_[8] |= 0x40;
            // Set bit 0x80 of byte 10 to use byte 9 for the Fahrenheit setting flag (0x40).
            if (fahrenheit_) {
                send_buf_[9] |= 0x40;
            }
            send_buf_[10] = 0x80;
        } else if (optional<uint32_t> minutes = get_sleep_timer_minutes()) {
            // Set sleep timer.
            // Byte 8 stores the kind (0x38) and high bits of number of minutes (0x7).
            // Byte 9 stores the low bits of the number of minutes.
            constexpr uint8_t timer_kind_sleep = 3;
            send_buf_[8] = timer_kind_sleep << 3;
            send_buf_[8] |= (*minutes >> 8) & 0b111;
            send_buf_[9] = *minutes & 0xff;
        }

        // Byte 11.
        send_buf_[11] = last_recv_status_[11];

        // Byte 12.
        send_buf_[12] = calc_checksum(send_buf_);

        ESP_LOGD(TAG, "sending %s", format_hex_pretty(send_buf_, MsgLen).c_str());
        UARTDevice::write_array(send_buf_, MsgLen);
        last_write_millis_ = millis();

        pending_status_change_ = false;
        pending_send_ = PendingSendKind::Status;
        last_sent_status_millis_ = last_write_millis_;

        // What the unit was told, in °C (the "Temp On Wire" diagnostic).
        if (thermistor == ThermistorSetting::Controller) {
            last_wire_room_temp_ =
                fahrenheit_ ? TempConversion::lgcelsius_to_celsius(temp) : temp;
        } else {
            last_wire_room_temp_ = NAN;
        }

        // If we sent an updated temperature to the AC, update temperature in HA too.
        // Slave controller temperature sensor is ignored. HA gets the uncapped value
        // (same rounding), so the heat stall nudge never shows on the climate card.
        if (!slave_ && thermistor == ThermistorSetting::Controller && ha_room_temp.has_value()) {
            float ha_temp = *ha_room_temp;
            if (fahrenheit_) {
                ha_temp = TempConversion::lgcelsius_to_celsius(ha_temp);
            }
            if (!float_equal(this->current_temperature, ha_temp)) {
                this->current_temperature = ha_temp;
                publish_state();
            }
        }
    }

    void send_type_a_settings_message() {
        if (last_recv_type_a_settings_[0] != 0xCA && last_recv_type_a_settings_[0] != 0xAA) {
            ESP_LOGE(TAG, "Unexpected missing previous CA/AA message");
            pending_type_a_settings_change_ = false;
            return;
        }

        // Copy settings from the CA/AA message we received.
        memcpy(send_buf_, last_recv_type_a_settings_, MsgLen);
        send_buf_[0] = slave_ ? 0x2A : 0xAA;

        // Bytes 2-6 store the installer fan speeds
        send_buf_[2] = fan_speed_[0];
        send_buf_[3] = fan_speed_[1];
        send_buf_[4] = fan_speed_[2];
        send_buf_[5] = fan_speed_[3];

        // Bytes 7-8 store vane positions.
        send_buf_[7] = (send_buf_[7] & 0xf0) | (vane_position_[0] & 0x0f); // Set vane 1
        send_buf_[7] = (send_buf_[7] & 0x0f) | ((vane_position_[1] & 0x0f) << 4); // Set vane 2
        send_buf_[8] = (send_buf_[8] & 0xf0) | (vane_position_[2] & 0x0f); // Set vane 3
        send_buf_[8] = (send_buf_[8] & 0x0f) | ((vane_position_[3] & 0x0f) << 4); // Set vane 4

        // Set auto dry setting.
        uint8_t b = send_buf_[11] & ~0x8;
        if (auto_dry_.state) {
            b |= 0x8;
        }
        send_buf_[11] = b;

        send_buf_[12] = calc_checksum(send_buf_);

        ESP_LOGD(TAG, "sending %s", format_hex_pretty(send_buf_, MsgLen).c_str());
        UARTDevice::write_array(send_buf_, MsgLen);
        last_write_millis_ = millis();

        pending_type_a_settings_change_ = false;
        pending_send_ = PendingSendKind::TypeA;
    }

    // 0xAE.10: a copy of the unit's last 0xCE.10 with byte 4 bit 1 (installer setting 46,
    // continuous fan) set to the target. Everything else (setting 51 in bit 2, silent mode,
    // defrost, cycle priority...) is echoed unchanged. Format per protocol.md, Type 6.
    void send_type_e_settings_message() {
        pending_type_e_settings_change_ = false;
        const uint8_t* last = last_recv_type_e_settings_[1];
        if (last[0] != 0xCE || last[1] != 0x10 || continuous_fan_target_ < 0) {
            ESP_LOGE(TAG, "No 0xCE.10 frame to base an 0xAE.10 write on");
            return;
        }
        memcpy(send_buf_, last, MsgLen);
        send_buf_[0] = slave_ ? 0x2E : 0xAE;
        send_buf_[4] = (send_buf_[4] & ~0x02) | (continuous_fan_target_ << 1);
        send_buf_[12] = calc_checksum(send_buf_);

        ESP_LOGI(TAG, "sending %s", format_hex_pretty(send_buf_, MsgLen).c_str());
        UARTDevice::write_array(send_buf_, MsgLen);
        last_write_millis_ = millis();
        pending_send_ = PendingSendKind::TypeE;
    }

    void send_type_b_settings_message(bool timed) {
        if (timed) {
            ESP_LOGD(TAG, "sending timed AB message");
        }
        if (last_recv_type_b_settings_[0] != 0xCB && last_recv_type_b_settings_[0] != 0xAB) {
            ESP_LOGE(TAG, "Unexpected missing previous CB/AB message");
            pending_type_b_settings_change_ = false;
            // Don't try to send another message immediately after.
            last_sent_recv_type_b_millis_ = millis();
            return;
        }

        // Copy settings from the CB/AB message we received.
        memcpy(send_buf_, last_recv_type_b_settings_, MsgLen);
        send_buf_[0] = slave_ ? 0x2B : 0xAB;

        // Set the high bit of the second byte to request a CB message from the unit.
        if (timed) {
            send_buf_[1] |= 0x80;
        } else {
            send_buf_[1] &= ~0x80;
        }

        // Byte 2 stores installer setting 15.
        send_buf_[2] = (send_buf_[2] & 0xC7) | (overheating_ << 3);

        // Byte 2 bits 6-7 store installer setting 27, if we're configured to write it.
        if (overcooling_target_ >= 0) {
            send_buf_[2] = (send_buf_[2] & 0x3F) | (overcooling_target_ << 6);
        }

        // Byte 9 bits 6-7 store installer setting 35, if we're configured to write it.
        if (cooling_thermal_off_fan_target_ >= 0) {
            send_buf_[9] = (send_buf_[9] & 0x3F) | (cooling_thermal_off_fan_target_ << 6);
        }

        send_buf_[12] = calc_checksum(send_buf_);

        ESP_LOGD(TAG, "sending %s", format_hex_pretty(send_buf_, MsgLen).c_str());
        UARTDevice::write_array(send_buf_, MsgLen);
        last_write_millis_ = millis();

        pending_type_b_settings_change_ = false;
        pending_send_ = PendingSendKind::TypeB;
        last_sent_recv_type_b_millis_ = last_write_millis_;
    }

    void process_message(const uint8_t* buffer) {
        ESP_LOGD(TAG, "received %s", format_hex_pretty(buffer, MsgLen).c_str());

        if (calc_checksum(buffer) != buffer[12]) {
            // When initializing, the unit sends an all-zeroes message as padding between
            // messages. Ignore those false checksum failures.
            auto is_zero = [](uint8_t b) { return b == 0; };
            if (std::all_of(buffer, buffer + MsgLen, is_zero)) {
                ESP_LOGD(TAG, "Ignoring padding message sent by unit");
                return;
            }
            ESP_LOGE(TAG, "invalid checksum %s", format_hex_pretty(buffer, MsgLen).c_str());
            return;
        }

        if (pending_send_ != PendingSendKind::None && memcmp(send_buf_, buffer, MsgLen) == 0) {
            ESP_LOGD(TAG, "verified send");

            // Queue a Type A message after verifying sending the
            // status message because some units set the vane position
            // to the default setting after changing swing mode or
            // operation mode.
            if (pending_send_ == PendingSendKind::Status) {
                if (operation_mode_changed_) {
                    pending_type_a_settings_change_ = true;
                    operation_mode_changed_ = false;
                }
                user_changed_settings_ = false;
            }

            pending_send_ = PendingSendKind::None;
            return;
        }

        // Determine message type.
        optional<MessageSender> sender;
        switch (buffer[0] & 0xf8) {
            case 0xC8:
                sender = MessageSender::Unit;
                break;
            case 0xA8:
                if (!slave_) {
                    // Ignore (our own?) master controller messages.
                    return;
                }
                sender = MessageSender::Master;
                break;
            case 0x28:
                if (slave_) {
                    // Ignore (our own?) slave controller messages.
                    return;
                }
                sender = MessageSender::Slave;
                break;
            default:
                return; // Unknown message sender. Ignore.
        }

        switch (buffer[0] & 0b111) {
            case 0: // 0xC8/A8/28
                process_status_message(*sender, buffer);
                break;
            case 1: // 0xC9
                process_capabilities_message(*sender, buffer);
                break;
            case 2: // 0xCA/AA/2A
                process_type_a_settings_message(*sender, buffer);
                break;
            case 3: // 0xCB/AB/2B
                process_type_b_settings_message(*sender, buffer);
                break;
            case 4: // 0xCC/AC/2C
                process_type_c_status_message(*sender, buffer);
                break;
            case 5: // 0xCD/AD/2D
                process_type_d_settings_message(*sender, buffer);
                break;
            case 6: // 0xCE/AE/2E
                process_type_e_status_message(*sender, buffer);
                break;
            case 7: // 0xCF/AF/2F
                process_type_f_status_message(*sender, buffer);
                break;
            default:
                return;
        }
    }

    void process_status_message(MessageSender sender, const uint8_t* buffer) {
        // Track instances of repeated status messages.  If the same
        // status message arrives enough times without the changed
        // settings bit set, accept it anyway, since a previous status
        // message with the changed settings bit set may have been
        // corrupted.
        if (memcmp(repeated_status_, buffer, MsgLen) == 0) {
            if (repeated_status_count_ < 255) {
                repeated_status_count_++;
            };
        } else {
            memcpy(repeated_status_, buffer, MsgLen);
            repeated_status_count_ = 1;
        }

        // To protect against corrupted messages, only allow settings
        // changes if this is the first status message received from
        // the LG unit, or if the settings changed bit is set.  If
        // settings are unexpectedly changed, ignore the entire
        // message.  However, if the same message without the settings
        // changed bit arrives sufficiently many times, accept it
        // anyway since the original change message may have been
        // corrupted.
        bool repeated_status_override =
            repeated_status_count_ >= repeated_status_threshold_;
        bool settings_changed = (buffer[1] & 0x01) != 0;
        bool changes_allowed = waiting_for_first_status || settings_changed ||
            repeated_status_override;

        uint8_t b = buffer[1];
        climate::ClimateMode new_mode;
        if ((b & 0x2) == 0) {
            new_mode = climate::CLIMATE_MODE_OFF;
        } else {
            uint8_t mode_val = (b >> 2) & 0b111;
            switch (mode_val) {
                case 0:
                    new_mode = climate::CLIMATE_MODE_COOL;
                    break;
                case 1:
                    new_mode = climate::CLIMATE_MODE_DRY;
                    break;
                case 2:
                    new_mode = climate::CLIMATE_MODE_FAN_ONLY;
                    break;
                case 3:
                    new_mode = climate::CLIMATE_MODE_HEAT_COOL;
                    break;
                case 4:
                    new_mode = climate::CLIMATE_MODE_HEAT;
                    break;
                default:
                    ESP_LOGE(TAG, "received invalid operation mode from AC (%u)", mode_val);
                    return;
            }
        }

        // The unit's own view, from every unit frame (before any early return below): what
        // it is actually doing, as distinct from wire_mode_, which is what we commanded.
        if (sender == MessageSender::Unit) {
            unit_mode_ = new_mode;
            unit_compressor_on_ = buffer[5] & 0x4;
            unit_preheat_ = buffer[3] & 0x8;
            unit_defrost_ = buffer[3] & 0x4;
            unit_error_ = buffer[11];
            unit_view_millis_ = millis();

            // Booted from an assist: a FAN_ONLY report is the assist we left running, not a
            // new intent. Keep sending the intent instead of adopting it, until the unit
            // reports anything else (it took the intent, or someone changed it) or 5 min pass.
            if (boot_from_assist_) {
                if (new_mode != climate::CLIMATE_MODE_FAN_ONLY || millis() > boot_assist_window_ms_ ||
                    !have_intended_ || intended_mode_ == climate::CLIMATE_MODE_FAN_ONLY) {
                    boot_from_assist_ = false;
                } else if (!assist_active_) {
                    if (!(user_changed_settings_ &&
                          (pending_status_change_ || pending_send_ == PendingSendKind::Status))) {
                        ESP_LOGW(TAG, "unit still in the FAN_ONLY of an assist from before the "
                                 "reboot; resending the intended mode %u", unsigned(intended_mode_));
                        restore_intended_to_state_();
                        memcpy(last_recv_status_, buffer, MsgLen);
                        user_changed_settings_ = true;
                        pending_status_change_ = true;
                        operation_mode_changed_ = true;
                        publish_state();
                    }
                    return;
                }
            }
        }

        uint8_t fan_val = b >> 5;
        climate::ClimateFanMode new_fan_mode;
        switch (fan_val) {
            case 0:
                new_fan_mode = climate::CLIMATE_FAN_LOW;
                break;
            case 1:
                new_fan_mode = climate::CLIMATE_FAN_MEDIUM;
                break;
            case 2:
                new_fan_mode = climate::CLIMATE_FAN_HIGH;
                break;
            case 3:
                new_fan_mode = climate::CLIMATE_FAN_AUTO;
                break;
            case 4:
                new_fan_mode = climate::CLIMATE_FAN_QUIET;
                break;
            case 5: // low-medium, see unit_fan_raw_
                new_fan_mode = climate::CLIMATE_FAN_LOW;
                break;
            case 6: // medium-high, see unit_fan_raw_
                new_fan_mode = climate::CLIMATE_FAN_MEDIUM;
                break;
            case 7:
                new_fan_mode = climate::CLIMATE_FAN_FOCUS;
                break;
            default:
                ESP_LOGE(TAG, "received unexpected fan mode from AC (%u)", fan_val);
                return;
        }

        bool horiz_swing = buffer[2] & 0x40;
        bool vert_swing = buffer[2] & 0x80;
        // Drop swing bits for an axis the unit doesn't have. A wall controller (PREMTB101)
        // sets vertical swing on our vaneless ducted units and the unit clears it; without
        // this the bit was adopted, published to HA and logged as an unexpected change.
        if (nvs_storage_.capabilities_message[0] != 0) {
            horiz_swing = horiz_swing && parse_capability(LgCapability::HORIZONTAL_SWING);
            vert_swing = vert_swing && parse_capability(LgCapability::VERTICAL_SWING);
        }
        climate::ClimateSwingMode new_swing_mode;
        if (horiz_swing && vert_swing) {
            new_swing_mode = climate::CLIMATE_SWING_BOTH;
        } else if (horiz_swing) {
            new_swing_mode = climate::CLIMATE_SWING_HORIZONTAL;
        } else if (vert_swing) {
            new_swing_mode = climate::CLIMATE_SWING_VERTICAL;
        } else {
            new_swing_mode = climate::CLIMATE_SWING_OFF;
        }

        float target = float((buffer[6] & 0xf) + 15);
        if (buffer[5] & 0x1) {
            target += 0.5;
        }
        if (fahrenheit_) {
            target = TempConversion::lgcelsius_to_celsius(target);
        }

        bool new_purifier = buffer[2] & 0x4;
        bool new_active_reservation = buffer[3] & 0x10;

        // Make all the changes if changes are allowed.
        bool mode_changed = wire_mode_ != new_mode;
        bool fan_mode_changed = this->fan_mode != new_fan_mode;
        bool swing_mode_changed = this->swing_mode != new_swing_mode;
        // Against what we sent, bump included: the unit echoing our bumped setpoint is
        // not a change.
        bool set_temperature_changed =
            !float_equal(effective_wire_target_(), target);
        bool purifier_changed = purifier_.state != new_purifier;
        bool reservation_changed = active_reservation_ != new_active_reservation;
        // Don't update our settings if we have a pending change/send,
        // because else we overwrite changes we still have to send (or
        // are sending) to the AC.
        if (user_changed_settings_ &&
            (pending_status_change_ ||
             pending_send_ == PendingSendKind::Status)) {
            if (sender == MessageSender::Slave && settings_changed) {
                // The controller repeats its final state ~1.5 s later, so the end
                // state usually lands even if this frame is dropped.
                ESP_LOGW(TAG, "wall controller change not applied: an outgoing change "
                         "is pending");
            } else {
                ESP_LOGD(TAG, "ignoring incoming settings changes because "
                         "of an outgoing pending change");
            }
            return;
        }

        if (sender == MessageSender::Unit) {
            uint32_t now = millis();
            if (last_unit_status_millis_ != 0 &&
                now - last_unit_status_millis_ > unit_silence_restart_ms_) {
                ESP_LOGW(TAG, "unit status resumed after %u s of silence (unit restart)",
                         unsigned((now - last_unit_status_millis_) / 1000));
                unit_restarts_++;
                if (unit_restarts_sensor_ != nullptr) {
                    unit_restarts_sensor_->publish_state(unit_restarts_);
                }
                // A restart re-arms reasserting after a give-up.
                reassert_suspended_ = false;
                reasserts_in_window_ = 0;
                // A re-run exchange pending through the silence waits from now for the
                // unit's power-on dump.
                if (reinit_requested_) {
                    reinit_requested_millis_ = now;
                }
            }
            last_unit_status_millis_ = now;

            // The unit's reset default, reported with the changed bit (or repeated enough
            // to be adopted without it): don't adopt it if the board was told something
            // else; resend that instead.
            if (reassert_after_unit_reset_ && (settings_changed || repeated_status_override) &&
                have_intended_ &&
                is_unit_reset_default_(buffer) &&
                (intended_mode_ != climate::CLIMATE_MODE_OFF ||
                 !float_equal(intended_target_, target)) &&
                try_reassert_(buffer)) {
                return;
            }
        }

        std::vector<const char*> wall_changes;
        if (changes_allowed) {
            if (mode_changed || fan_mode_changed || swing_mode_changed ||
                set_temperature_changed || purifier_changed ||
                reservation_changed) {

                if (!settings_changed && repeated_status_override) {
                    ESP_LOGW(TAG, "accepting settings change without "
                             "changed bit set after the same status "
                             "message has been received consecutively "
                             "%d times", repeated_status_count_);
                }

                // A deliberate change at a slave wall controller (changed bit set; never
                // the repeated-message override). Swing is ignored: the controller sets
                // its own swing bits even on units without vanes, and the unit corrects
                // them. One frame per press; the controller repeats its final state
                // ~1.5 s later, which matches the state adopted here, so it changes
                // nothing and fires nothing.
                if (sender == MessageSender::Slave && settings_changed &&
                    !waiting_for_first_status) {
                    if (mode_changed) {
                        bool was_off = wire_mode_ == climate::CLIMATE_MODE_OFF;
                        bool now_off = new_mode == climate::CLIMATE_MODE_OFF;
                        wall_changes.push_back(was_off != now_off ? "power" : "mode");
                    }
                    if (fan_mode_changed) {
                        wall_changes.push_back("fan");
                    }
                    if (set_temperature_changed) {
                        wall_changes.push_back("setpoint");
                    }
                }

                wire_mode_ = new_mode;
                this->fan_mode = new_fan_mode;
                if (fan_val == 5 || fan_val == 6) {
                    unit_fan_raw_ = fan_val;
                    unit_fan_mapped_ = new_fan_mode;
                } else {
                    unit_fan_raw_ = 0xFF;
                }
                if (swing_mode_changed) {
                    // Avoid calling set_swing_mode unless the swing
                    // mode has actually changed, since it sends a
                    // 0xAA message.
                    set_swing_mode(new_swing_mode);
                }
                // The unit reports the setpoint it holds, bump included.
                wire_target_ = set_temperature_changed ? target : target - wire_target_bump_applied_c_;
                if (set_temperature_changed && wire_target_bump_applied_c_ != 0) {
                    // A real change from the unit or a wall controller: take it as the
                    // setpoint, drop the bump; a renewed lease re-applies it on top.
                    wire_target_bump_applied_c_ = 0;
                }
                ignore_callbacks_ = true;
                purifier_.publish_state(buffer[2] & 0x4);
                ignore_callbacks_ = false;
                active_reservation_ = buffer[3] & 0x10;
                // A change the unit made that we accepted is now the state to hold.
                // During the dehumidifier assist only a mode/power change does that (and
                // ends the assist); a setpoint change is the new intended setpoint, and a
                // fan change at the wall just changes the assist's fan.
                if (assist_active_ && !mode_changed) {
                    if (set_temperature_changed) {
                        intended_target_ = target;
                        save_assist_();
                    }
                } else {
                    if (assist_active_) {
                        ESP_LOGI(TAG, "%s changed the mode during dehumidifier assist: "
                                 "ending it", sender == MessageSender::Slave ? "wall" : "unit");
                    }
                    remember_intended_();
                }
                range_adopt_intent_();
                if (sender == MessageSender::Unit && !waiting_for_first_status) {
                    note_unit_change_("adopted", buffer);
                }
            }
        } else {
            std::vector<std::string> changes;
            if (mode_changed) {
                changes.push_back("mode");
            }
            if (fan_mode_changed) {
                changes.push_back("fan mode");
            }
            if (swing_mode_changed) {
                changes.push_back("swing mode");
            }
            if (set_temperature_changed) {
                changes.push_back("set temperature");
            }
            if (purifier_changed) {
                changes.push_back("purifier");
            }
            if (reservation_changed) {
                changes.push_back("timer reservation");
            }

            if (changes.size() > 0) {
                std::string change_str;
                bool first = true;
                for (const std::string& change : changes) {
                    if (first) {
                        first = false;
                    } else {
                        change_str += ", ";
                    }
                    change_str += change;
                }

                const char* times = "time";
                if (repeated_status_count_ > 1) {
                    times = "times";
                }
                ESP_LOGE(TAG, "ignoring status message with unexpected "
                         "changes without changed bit set: %s; "
                         "exact message received consecutively %d %s "
                         "(will be accepted after %d times)",
                         change_str.c_str(), repeated_status_count_,
                         times, repeated_status_threshold_);
                return;
            }
        }

        // Consider slave controller initialized if we received a
        // status message from the other controller or the unit.
        if (slave_) {
            is_initializing_ = false;
        }
        waiting_for_first_status = false;

        defrost_.publish_state(buffer[3] & 0x4);
        bool preheating = buffer[3] & 0x8;
        preheat_.publish_state(preheating);

        if (sender == MessageSender::Unit) {
            error_code_.publish_state(buffer[11]);
        }

        // When turning on the outdoor unit, the AC sometimes reports ON => OFF => ON within a
        // few seconds. No big deal but it causes noisy state changes in HA. Only report OFF if
        // the last state change was at least 8 seconds ago.
        bool outdoor_on = buffer[5] & 0x4;
        bool outdoor_changed = outdoor_.state != outdoor_on;
        if (outdoor_on) {
            outdoor_.publish_state(true);
        } else if (millis() - last_outdoor_change_millis_ > 8000) {
            outdoor_.publish_state(false);
        }
        if (outdoor_changed) {
            last_outdoor_change_millis_ = millis();
        }

        if (sender == MessageSender::Unit && !auto_dry_.is_internal()) {
            bool unit_off = (buffer[1] & 0x2) == 0;
            bool drying = (buffer[10] & 0x10) && unit_off;
            auto_dry_active_.publish_state(drying);
        }

        bool read_temp = false;
        if (slave_) {
            // Let the slave controller report the temperature from the master.
            read_temp = (sender == MessageSender::Master);
        } else {
            // Report the unit's room temperature only if we're using the internal thermistor.
            // With an external temperature sensor, some units report the temperature we sent and
            // others always send the internal temperature.
            read_temp = (sender == MessageSender::Unit && internal_thermistor_.state);
        }
        if (read_temp) {
            float room_temp = float(buffer[7] & 0x3F) / 2 + 10;
            if (fahrenheit_) {
                room_temp = TempConversion::lgcelsius_to_celsius(room_temp);
            }
            if (!float_equal(this->current_temperature, room_temp)) {
                this->current_temperature = room_temp;
                publish_state();
            }
        }

        // NOTE: PR #172 (upstream) had early "ignoring because pending
        // change/send" returns here (each still updating the action
        // telemetry before bailing), matching the pre-#168 control flow.
        // #168's rearchitecture already removed the equivalent guard from
        // this location -- the same "don't overwrite a pending outgoing
        // change" concern is now handled earlier in this function via
        // user_changed_settings_. Reintroducing pending_status_change_/
        // pending_send_ checks here would be redundant against that and
        // would double-guard against #168's now-different semantics for
        // those flags. Net effect of dropping this hunk: action telemetry
        // simply updates on the next status message instead of this one,
        // in the narrow case where this one was a self-echo of a pending
        // change -- not lost, just deferred by one cycle. The normal-path
        // set_action_from_status_() call below (unconflicted, from #172)
        // still runs every time.
        if (sender != MessageSender::Slave) {
            memcpy(last_recv_status_, buffer, MsgLen);
        }

        // Set or clear sleep timer.
        ignore_callbacks_ = true;
        if (sleep_timer_target_millis_.has_value() && !active_reservation_) {
            sleep_timer_.publish_state(0);
        } else if (((buffer[8] >> 3) & 0x7) == 3) {
            uint32_t minutes = (uint32_t(buffer[8] & 0x7) << 8) | buffer[9];
            sleep_timer_.publish_state(minutes);
        }
        ignore_callbacks_ = false;

        set_action_from_status_(outdoor_.state, preheating, defrost_.state, buffer[7]);
        publish_state();

        // After publish_state(), so a listener reading the climate state sees the change.
        for (const char* what : wall_changes) {
            ESP_LOGI(TAG, "wall controller changed %s (setpoint now %.1f C)", what,
                     wire_target_);
            wall_controller_change_callback_.call(std::string(what));
        }
    }

    // Re-run the exchange the board does at boot: the next status asks the unit for its
    // settings (byte 8 0x40), its CA/CB are echoed back when they arrive, and the commanded
    // state is resent with the changed bit reinit_send_delay_ms_ after its capabilities
    // frame. A setting landing right after such an exchange is what cleared Z6's
    // post-restart latch each time (2026-10-28, 10-31, 11-04); a plain resend did not.
    void request_reinit_(const char* why) {
        if (reinit_requested_) {
            return;
        }
        ESP_LOGW(TAG, "re-running the startup exchange (%s)", why);
        reinit_requested_ = true;
        reinit_requested_millis_ = millis();
        reinit_echo_type_a_ = true;
        reinit_echo_type_b_ = true;
        is_initializing_ = true;
        pending_status_change_ = true;
    }

    // One line per unit-originated change; the sequence number makes each event a distinct
    // state in HA's history even when the frame repeats.
    void note_unit_change_(const char* outcome, const uint8_t* buffer) {
        unit_change_seq_++;
        if (last_unit_change_ != nullptr) {
            last_unit_change_->publish_state("#" + std::to_string(unit_change_seq_) + " " +
                                             outcome + " " + format_frame_(buffer));
        }
    }

    // The current state becomes the state to hold. That replaces whatever the dehumidifier
    // assist was holding, so it also ends the assist.
    void remember_intended_() {
        intended_mode_ = wire_mode_;
        intended_target_ = wire_target_;
        intended_fan_mode_ = this->fan_mode;
        have_intended_ = true;
        if (assist_active_) {
            assist_active_ = false;
            save_assist_();
        }
    }

    void restore_intended_to_state_() {
        if (!have_intended_) {
            return;
        }
        wire_mode_ = intended_mode_;
        wire_target_ = intended_target_;
        this->fan_mode = intended_fan_mode_;
        unit_fan_raw_ = 0xFF;
        if (wire_mode_ == climate::CLIMATE_MODE_OFF) {
            this->action = climate::CLIMATE_ACTION_OFF;
        } else if (wire_mode_ == climate::CLIMATE_MODE_FAN_ONLY) {
            this->action = climate::CLIMATE_ACTION_FAN;
        } else {
            this->action = climate::CLIMATE_ACTION_IDLE;
        }
    }

    // Ends the assist without a send of its own: the caller is about to resend the intent.
    void drop_assist_for_resend_() {
        if (assist_active_) {
            ESP_LOGI(TAG, "dehumidifier assist ended by a resend of the commanded state");
            assist_active_ = false;
            save_assist_();
        }
    }

    void save_assist_() {
        AssistStore s{};
        s.active = assist_active_ ? 1 : 0;
        s.mode = uint8_t(intended_mode_);
        s.has_fan = intended_fan_mode_.has_value() ? 1 : 0;
        s.fan = intended_fan_mode_.has_value() ? uint8_t(*intended_fan_mode_) : 0;
        s.target = intended_target_;
        assist_pref_.save(&s);
    }

    // OFF (byte 1 power bit clear) at exactly 18.0 °C (byte 6 low nibble 3, byte 5 half-degree
    // bit clear), in the unit's own Celsius encoding regardless of fahrenheit_.
    static bool is_unit_reset_default_(const uint8_t* buffer) {
        return (buffer[1] & 0x02) == 0 && (buffer[6] & 0x0f) == 3 && (buffer[5] & 0x01) == 0;
    }

    // Returns true if the reset was answered with a reassert (caller must not adopt it),
    // false if the rate limit says to accept it.
    bool try_reassert_(const uint8_t* buffer) {
        uint32_t now = millis();
        bool same_event = last_reassert_millis_ != 0 &&
                          now - last_reassert_millis_ < reassert_event_ms_;
        if (!same_event) {
            if (reassert_suspended_) {
                return false;
            }
            if (reasserts_in_window_ == 0 ||
                now - reassert_window_start_millis_ > reassert_window_ms_) {
                reassert_window_start_millis_ = now;
                reasserts_in_window_ = 0;
            }
            if (reasserts_in_window_ >= max_reasserts_per_window_) {
                ESP_LOGE(TAG, "unit reset to OFF / 18 C again after %u reasserts in %u min; "
                         "accepting it until the unit restarts or HA sends a command",
                         unsigned(reasserts_in_window_),
                         unsigned(reassert_window_ms_ / 60000));
                reassert_suspended_ = true;
                note_unit_change_("gave up", buffer);
                return false;
            }
            reasserts_in_window_++;
            reassert_total_++;
            ESP_LOGW(TAG, "unit dropped to its reset default (OFF / 18 C, changed bit): %s; "
                     "reasserting the commanded state (%u of %u in this window)",
                     format_hex_pretty(buffer, MsgLen).c_str(),
                     unsigned(reasserts_in_window_), unsigned(max_reasserts_per_window_));
            if (unit_reset_reasserts_ != nullptr) {
                unit_reset_reasserts_->publish_state(reassert_total_);
            }
            note_unit_change_("reasserted", buffer);
            request_reinit_("unit reset to OFF / 18 C");
            // Anchored to the event's first frame, so a steady stream of resets can't
            // keep extending one "event" past the rate limit.
            last_reassert_millis_ = now;
        }

        drop_assist_for_resend_();
        wire_mode_ = intended_mode_;
        wire_target_ = intended_target_;
        this->fan_mode = intended_fan_mode_;
        unit_fan_raw_ = 0xFF;
        // Keep the bytes we echo back (3, 4, 5, 10, 11) current.
        memcpy(last_recv_status_, buffer, MsgLen);
        user_changed_settings_ = true;
        pending_status_change_ = true;
        publish_state();
        return true;
    }

    void process_capabilities_message(MessageSender sender, const uint8_t* buffer) {
        // Capabilities message. The unit sends this with the other settings so we're now
        // initialized.

        if (sender != MessageSender::Unit) {
            ESP_LOGE(TAG, "ignoring capabilities message not from unit");
            return;
        }

        publish_if_changed_(capabilities_raw_, format_frame_(buffer));

        // Check if we need to update the capabilities message.
        if (nvs_storage_.capabilities_message[0] == 0 ||
            std::memcmp(nvs_storage_.capabilities_message, buffer, MsgLen - 1) != 0) {

            bool needsRestart = (nvs_storage_.capabilities_message[0] == 0);

            ESPPreferenceObject pref = global_preferences->make_preference<NVSStorage>(this->get_object_id_hash() ^ NVS_STORAGE_VERSION);
            memcpy(nvs_storage_.capabilities_message, buffer, MsgLen);

            // If no capabilities were stored in NVS before, restart to make sure we get the correct traits for climate
            // No restart just on changes (which is unlikely anyway) to make sure we don't end up in a bootloop for faulty devices / communication
            if (needsRestart) {
                pref.save(&nvs_storage_);
                global_preferences->sync();
                ESP_LOGD(TAG, "restarting to apply initial capabilities");
                App.safe_reboot();
            }
            else {
                ESP_LOGD(TAG, "updated device capabilities, manual restart required to take effect");
            }
        }

        is_initializing_ = false;

        // A re-run startup exchange is complete once the unit's capabilities frame arrives
        // (requested, or sent by the unit on its own at power-on): resend the commanded
        // state with the changed bit, a little after the rest of the dump.
        if (reinit_requested_) {
            reinit_requested_ = false;
            set_timeout("reinit_send", reinit_send_delay_ms_, [this]() {
                if (have_intended_) {
                    drop_assist_for_resend_();
                    wire_mode_ = intended_mode_;
                    wire_target_ = intended_target_;
                    this->fan_mode = intended_fan_mode_;
                    unit_fan_raw_ = 0xFF;
                }
                ESP_LOGW(TAG, "startup exchange done; resending the commanded state");
                user_changed_settings_ = true;
                pending_status_change_ = true;
                publish_state();
            });
        }
    }

    void process_type_a_settings_message(MessageSender sender, const uint8_t* buffer) {
        // Send settings the first time we receive a 0xCA message (or the first after a
        // re-run startup exchange).
        if (sender != MessageSender::Slave) {
            bool first_time = last_recv_type_a_settings_[0] == 0 || reinit_echo_type_a_;
            reinit_echo_type_a_ = false;
            memcpy(last_recv_type_a_settings_, buffer, MsgLen);
            if (first_time) {
                pending_type_a_settings_change_ = true;
            }
        }

        // Handle vane 1 position change
        uint8_t vane1 = buffer[7] & 0x0F;
        if (vane1 <= 6) {
            vane_position_[0] = vane1;
            vane_select_1_.publish_state(*vane_select_1_.at(vane1));
        } else {
            ESP_LOGE(TAG, "Unexpected vane 1 position: %u", vane1);
        }

        // Handle vane 2 position change
        uint8_t vane2 = (buffer[7] >> 4) & 0x0F;
        if (vane2 <= 6) {
            vane_position_[1] = vane2;
            vane_select_2_.publish_state(*vane_select_2_.at(vane2));
        } else {
            ESP_LOGE(TAG, "Unexpected vane 2 position: %u", vane2);
        }

        // Handle vane 3 position change
        uint8_t vane3 = buffer[8] & 0x0F;
        if (vane3 <= 6) {
            vane_position_[2] = vane3;
            vane_select_3_.publish_state(*vane_select_3_.at(vane3));
        } else {
            ESP_LOGE(TAG, "Unexpected vane 3 position: %u", vane3);
        }

        // Handle vane 4 position change
        uint8_t vane4 = (buffer[8] >> 4) & 0x0F;
        if (vane4 <= 6) {
            vane_position_[3] = vane4;
            vane_select_4_.publish_state(*vane_select_4_.at(vane4));
        } else {
            ESP_LOGE(TAG, "Unexpected vane 4 position: %u", vane4);
        }

        ignore_callbacks_ = true;
        auto_dry_.publish_state(buffer[11] & 0x8);
        ignore_callbacks_ = false;

        if (sender != MessageSender::Slave) {
            // Handle fan speed 0 (slow) change
            fan_speed_[0] = buffer[2];
            fan_speed_slow_.publish_state(fan_speed_[0]);

            // Handle fan speed 1 (low) change
            fan_speed_[1] = buffer[3];
            fan_speed_low_.publish_state(fan_speed_[1]);

            // Handle fan speed 2 (medium) change
            fan_speed_[2] = buffer[4];
            fan_speed_medium_.publish_state(fan_speed_[2]);

            // Handle fan speed 3 (high) change
            fan_speed_[3] = buffer[5];
            fan_speed_high_.publish_state(fan_speed_[3]);
        }
    }

    void process_type_b_settings_message(MessageSender sender, const uint8_t* buffer) {
        // Ignore this message from other controllers.
        if (sender != MessageSender::Unit) {
            return;
        }

        // Send installer settings the first time we receive a 0xCB message (or the first
        // after a re-run startup exchange).
        bool first_time = last_recv_type_b_settings_[0] == 0 || reinit_echo_type_b_;
        reinit_echo_type_b_ = false;
        memcpy(last_recv_type_b_settings_, buffer, MsgLen);
        if (first_time) {
            pending_type_b_settings_change_ = true;
        }

        last_sent_recv_type_b_millis_ = millis();

        uint8_t overheating = (buffer[2] >> 3) & 0b111;
        if (overheating <= 4) {
            overheating_ = overheating;
            overheating_select_.publish_state(*overheating_select_.at(overheating));
        } else {
            ESP_LOGE(TAG, "Unexpected overheating value: %u", overheating);
        }

        // Byte 2 bits 6-7 = over cooling (installer setting 27), byte 9 bits 6-7 = fan in
        // cooling thermal off (installer setting 35). Outgoing 0xAB messages start from a copy
        // of this message, so both are echoed back unchanged unless overcooling_setting /
        // cooling_thermal_off_fan_setting is set.
        uint8_t overcooling = (buffer[2] >> 6) & 0b11;
        if (overcooling_ != nullptr) {
            overcooling_->publish_state(overcooling);
        }
        if (overcooling_target_ >= 0 && overcooling != overcooling_target_) {
            if (overcooling_write_attempts_ < 3) {
                overcooling_write_attempts_++;
                ESP_LOGD(TAG, "Setting over cooling installer setting: %u -> %d (attempt %u)",
                         overcooling, overcooling_target_, overcooling_write_attempts_);
                pending_type_b_settings_change_ = true;
            } else if (overcooling_write_attempts_ == 3) {
                overcooling_write_attempts_++;
                ESP_LOGE(TAG, "Unit did not accept over cooling %d (still %u)", overcooling_target_, overcooling);
            }
        }
        uint8_t thermal_off_fan = (buffer[9] >> 6) & 0b11;
        if (cooling_thermal_off_fan_ != nullptr) {
            cooling_thermal_off_fan_->publish_state(thermal_off_fan);
        }
        if (cooling_thermal_off_fan_target_ >= 0 && thermal_off_fan != cooling_thermal_off_fan_target_) {
            if (cooling_thermal_off_fan_write_attempts_ < 3) {
                cooling_thermal_off_fan_write_attempts_++;
                ESP_LOGD(TAG, "Setting cooling thermal-off fan installer setting: %u -> %d (attempt %u)",
                         thermal_off_fan, cooling_thermal_off_fan_target_, cooling_thermal_off_fan_write_attempts_);
                pending_type_b_settings_change_ = true;
            } else if (cooling_thermal_off_fan_write_attempts_ == 3) {
                cooling_thermal_off_fan_write_attempts_++;
                ESP_LOGE(TAG, "Unit did not accept cooling thermal-off fan %d (still %u)",
                         cooling_thermal_off_fan_target_, thermal_off_fan);
            }
        }
        // Byte 6 bit 2 = centigrade control (installer setting 17): 0 = 1 °C, 1 = 0.5 °C.
        if (temperature_control_step_ != nullptr) {
            temperature_control_step_->publish_state((buffer[6] >> 2) & 0b1);
        }
        // Byte 10 bits 0-3 = static pressure step (installer setting 32).
        if (static_pressure_step_ != nullptr) {
            static_pressure_step_->publish_state(buffer[10] & 0x0F);
        }
        // Raw frame for decoding (model/capacity codes in bytes 8-9). The pipe temperatures
        // (bytes 3-5) and so the checksum (byte 12) change every frame and have their own
        // sensors, so they are masked: the text then changes only with a setting.
        if (installer_settings_raw_ != nullptr) {
            std::string raw = format_frame_(buffer);
            for (size_t i : {size_t(3), size_t(4), size_t(5), MsgLen - 1}) {
                raw[i * 3] = '-';
                raw[i * 3 + 1] = '-';
            }
            publish_if_changed_(installer_settings_raw_, raw);
        }

        // Table mapping a byte value to degrees Celsius based on values displayed by PREMTB100.
        // INT8_MIN indicates an invalid value.
        static constexpr int8_t PipeTempTable[] = {
            /* 0x00 */ INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN,
                       INT8_MIN, INT8_MIN, INT8_MIN, 108, 104, 101, 100, 98, 95,
            /* 0x10 */ 93, 91, 89, 87, 85, 84, 82, 81, 79, 78, 76, 75, 74, 73, 72, 71,
            /* 0x20 */ 70, 68, 68, 67, 66, 65, 64, 63, 62, 61, 60, 60, 59, 58, 57, 57,
            /* 0x30 */ 56, 55, 55, 54, 53, 53, 52, 52, 51, 50, 50, 49, 49, 48, 47, 47,
            /* 0x40 */ 46, 46, 45, 45, 44, 44, 43, 43, 42, 42, 41, 41, 40, 40, 39, 39,
            /* 0x50 */ 39, 38, 38, 37, 37, 36, 36, 36, 35, 35, 34, 34, 33, 33, 33, 32,
            /* 0x60 */ 32, 31, 31, 31, 30, 30, 30, 29, 29, 29, 28, 28, 27, 27, 27, 26,
            /* 0x70 */ 26, 26, 25, 25, 24, 24, 24, 23, 23, 23, 22, 22, 22, 21, 21, 21,
            /* 0x80 */ 20, 20, 20, 19, 19, 19, 18, 18, 18, 17, 17, 17, 16, 16, 16, 15,
            /* 0x90 */ 15, 15, 14, 14, 14, 13, 13, 13, 12, 12, 12, 11, 11, 11, 10, 10,
            /* 0xa0 */ 10, 9, 9, 9, 8, 8, 8, 7, 7, 6, 6, 6, 5, 5, 5, 4,
            /* 0xb0 */ 4, 4, 3, 3, 3, 2, 2, 2, 1, 1, 0, 0, 0, 0, 0, -1,
            /* 0xc0 */ -1, -2, -2, -2, -3, -3, -4, -4, -5, -5, -5, -6, -6, -7, -7, -8,
            /* 0xd0 */ -8, -9, -9, -9, -10, -10, -11, -11, -12, -12, -13, -14, -14, -15, -15, -16,
            /* 0xe0 */ -16, -17, -18, -18, -19, -20, -20, -21, -22, -22, -23, -24, -25, -26, -27,
                       -28,
            /* 0xf0 */ -29, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN,
                       INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN, INT8_MIN
        };
        static_assert(sizeof(PipeTempTable) == 256);
        static_assert(PipeTempTable[UINT8_MAX] == INT8_MIN);

        int8_t pipe_temp_in = PipeTempTable[buffer[3]];
        if (pipe_temp_in != INT8_MIN) {
            pipe_temp_in_.publish_state(pipe_temp_in);
        }

        int8_t pipe_temp_out = PipeTempTable[buffer[4]];
        if (pipe_temp_out != INT8_MIN) {
            pipe_temp_out_.publish_state(pipe_temp_out);
        }

        int8_t pipe_temp_mid = PipeTempTable[buffer[5]];
        if (pipe_temp_mid != INT8_MIN) {
            pipe_temp_mid_.publish_state(pipe_temp_mid);
        }
    }

    static float decode_power_uint24_(const uint8_t* buffer, size_t offset, float divisor) {
        // Plain big-endian 24-bit integers, per the #170 review: CF.02.00.02.29 = 553 W matched
        // the LG app (0.55 kW). The earlier nibble-decimal decode made the 0xCC counter go
        // backwards when a low nibble rolled F->0 (0x02CF -> 0x02D0 read as 33.5 -> 33.0 kWh).
        uint32_t result = (uint32_t(buffer[offset]) << 16) | (uint32_t(buffer[offset + 1]) << 8) |
                          buffer[offset + 2];
        return result / divisor;
    }

    void process_type_c_status_message(MessageSender sender, const uint8_t* buffer) {
        if (sender != MessageSender::Unit) {
            return;
        }
        if (power_consumption_ != nullptr) {
            power_consumption_->publish_state(decode_power_uint24_(buffer, 3, 10.0f));
        }
        // Bytes 1-2: filter time left in hours, 12 bits (byte 2 bits 6-7 are other flags).
        // Counts down one per hour of the unit being ON (Z6 capture, 2026-11-06).
        if (filter_hours_left_ != nullptr) {
            filter_hours_left_->publish_state(((buffer[2] & 0x0F) << 8) | buffer[1]);
        }
    }

    void process_type_f_status_message(MessageSender sender, const uint8_t* buffer) {
        if (sender != MessageSender::Unit) {
            return;
        }
        if (current_power_ != nullptr) {
            current_power_->publish_state(decode_power_uint24_(buffer, 2, 1000.0f));
        }
        // Byte 11: the indoor fan's actual running speed (0 = stopped). Found by
        // stepping LOW/MEDIUM/HIGH on an LVN241HV4 (2026-11-04); see climate.py.
        if (reported_fan_speed_ != nullptr) {
            reported_fan_speed_->publish_state(buffer[11]);
        }
    }

    static uint16_t decode_uint16_(const uint8_t* buffer, size_t offset) {
        return (uint16_t(buffer[offset]) << 8) | buffer[offset + 1];
    }

    static std::string format_frame_(const uint8_t* buffer) {
        char hex[MsgLen * 3];
        for (size_t i = 0; i < MsgLen; i++) {
            snprintf(hex + i * 3, 4, i + 1 < MsgLen ? "%02X." : "%02X", buffer[i]);
        }
        return std::string(hex);
    }

    static void publish_if_changed_(text_sensor::TextSensor* sensor, const std::string& value) {
        if (sensor != nullptr && (!sensor->has_state() || sensor->get_state() != value)) {
            sensor->publish_state(value);
        }
    }

    // Type 5 (0xCD): advanced installer settings, mostly undocumented. Raw only.
    void process_type_d_settings_message(MessageSender sender, const uint8_t* buffer) {
        if (sender != MessageSender::Unit) {
            return;
        }
        publish_if_changed_(advanced_settings_raw_, format_frame_(buffer));
    }

    void process_type_e_settings_message(const uint8_t* buffer) {
        int slot;
        switch (buffer[1]) {
            case 0x00: slot = 0; break;
            case 0x10: slot = 1; break;
            case 0x11: slot = 2; break;
            case 0x12: slot = 3; break;
            default: return;
        }
        memcpy(last_recv_type_e_settings_[slot], buffer, MsgLen);

        // 0xCE.10 byte 4: bit 1 = continuous fan (installer setting 46), bit 2 =
        // temperature-based fan speed auto (51).
        if (buffer[1] == 0x10) {
            uint8_t continuous_fan = (buffer[4] >> 1) & 0b1;
            if (continuous_fan_ != nullptr) {
                continuous_fan_->publish_state(continuous_fan);
            }
            if (continuous_fan_target_ >= 0 && continuous_fan != continuous_fan_target_) {
                if (continuous_fan_write_attempts_ < 3) {
                    continuous_fan_write_attempts_++;
                    ESP_LOGI(TAG, "Setting continuous fan installer setting: %u -> %d (attempt %u)",
                             continuous_fan, continuous_fan_target_, continuous_fan_write_attempts_);
                    pending_type_e_settings_change_ = true;
                } else if (continuous_fan_write_attempts_ == 3) {
                    continuous_fan_write_attempts_++;
                    ESP_LOGE(TAG, "Unit did not accept continuous fan %d (still %u)",
                             continuous_fan_target_, continuous_fan);
                }
            }
            if (temperature_based_fan_auto_ != nullptr) {
                temperature_based_fan_auto_->publish_state((buffer[4] >> 2) & 0b1);
            }
        }

        // One string for all four sub-frames, those not yet received left out.
        std::string all;
        for (auto& frame : last_recv_type_e_settings_) {
            if (frame[0] == 0) {
                continue;
            }
            if (!all.empty()) {
                all += " ";
            }
            all += format_frame_(frame);
        }
        publish_if_changed_(extended_settings_raw_, all);
    }

    void process_type_e_status_message(MessageSender sender, const uint8_t* buffer) {
        if (sender == MessageSender::Unit && buffer[1] != 0x80) {
            process_type_e_settings_message(buffer);
            return;
        }
        if (sender == MessageSender::Slave || buffer[1] != 0x80) {
            return;
        }

        if (humidity_ != nullptr) {
            humidity_->publish_state(buffer[2]);
        }
        if (fan_operation_time_ != nullptr) {
            fan_operation_time_->publish_state(decode_uint16_(buffer, 3));
        }
        // Bytes 6-7: upstream's "IDU operation time", but on our units it counts hours with
        // mains power (it ticks while OFF), not hours ON. Name kept; see climate.py.
        if (indoor_unit_operation_time_ != nullptr) {
            indoor_unit_operation_time_->publish_state(decode_uint16_(buffer, 6));
        }
        if (precise_room_temperature_ != nullptr) {
            precise_room_temperature_->publish_state(float(buffer[10]) + float(buffer[11]) / 10.0f);
        }
    }

    void update() {
        uint32_t millis_now = millis();

        // Handle sleep timer.
        if (sleep_timer_target_millis_.has_value()) {
            int32_t diff = int32_t(sleep_timer_target_millis_.value() - millis_now);
            if (diff <= 0) {
                ESP_LOGD(TAG, "Turning off for sleep timer");
                sleep_timer_target_millis_.reset();
                active_reservation_= false;
                ignore_callbacks_ = true;
                sleep_timer_.publish_state(0);
                ignore_callbacks_ = false;
                wire_mode_ = climate::CLIMATE_MODE_OFF;
                range_on_ = false;
                this->action = climate::CLIMATE_ACTION_OFF;
                pending_status_change_ = true;
                remember_intended_();
                publish_state();
            } else if (optional<uint32_t> minutes = get_sleep_timer_minutes()) {
                if (!float_equal(sleep_timer_.state, *minutes)) {
                    ignore_callbacks_ = true;
                    sleep_timer_.publish_state(*minutes);
                    ignore_callbacks_ = false;
                }
            }
        }

        if (slave_ && is_initializing_) {
            ESP_LOGD(TAG, "Not sending, waiting for other controller or unit to send first");
        }

        // Send an AB message every 10 minutes to request pipe temperature values.
        if (!slave_ && millis_now - last_sent_recv_type_b_millis_ > 10 * 60 * 1000) {
            pending_type_b_timed_message_ = true;
        }

        // A re-run startup exchange whose dump never came while the unit was talking: stop
        // asking, so is_initializing_ can't stick.
        if (reinit_requested_ && millis_now - reinit_requested_millis_ > reinit_timeout_ms_ &&
            last_unit_status_millis_ != 0 &&
            millis_now - last_unit_status_millis_ < reinit_timeout_ms_) {
            ESP_LOGE(TAG, "unit sent no settings dump after the re-run startup exchange; giving up");
            reinit_requested_ = false;
            reinit_echo_type_a_ = false;
            reinit_echo_type_b_ = false;
            is_initializing_ = false;
        }

        range_tick_();

        // Send a status message every 20 seconds.
        // Slave controllers only send a status message when settings are changed.
        if (!slave_ && millis_now - last_sent_status_millis_ > 20 * 1000) {
            pending_status_change_ = true;
        }
    }
};

// on_wall_controller_change: `change` is "setpoint", "mode", "power" or "fan".
class WallControllerChangeTrigger : public Trigger<std::string> {
  public:
    explicit WallControllerChangeTrigger(LgController* parent) {
        parent->add_on_wall_controller_change_callback(
            [this](const std::string& change) { this->trigger(change); });
    }
};

} // namespace esphome::lg_controller
