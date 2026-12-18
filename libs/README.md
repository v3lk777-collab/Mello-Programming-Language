# Mello Programming Language Libraries

## Libraries (`use`)

### `lcd`

An I2C character LCD driver (`LCD(sda, scl, lcd_rows, lcd_columns)`) for 16×2 and 20×4 displays via PCF8574.

| Method | Description |
|---|---|
| `print(text)` | Prints text at the current cursor position with automatic line wrapping |
| `println(text)` | Prints text and moves the cursor to the beginning of the next row |
| `set_cursor(col, row)` | Moves the cursor to a specific column and row |
| `clear()` / `home()` | Clears the display or resets the cursor to `(0, 0)` |
| `backlight_on()` / `backlight_off()` | Turns the LCD backlight on or off |

### `oled`

A 128×64 I2C OLED display driver (`SSD1306(sda, scl)`) with a built-in 5×7 ASCII font.

| Method | Description |
|---|---|
| `print(text)` / `println(text)` | Prints text with automatic cursor tracking and page wrapping |
| `draw_char(c, column, page)` | Draws a single ASCII character at a specific column (`0..122`) and page (`0..7`) |
| `draw_line(page)` | Draws a horizontal divider line across the specified page (`0..7`) |
| `set_cursor(page, column)` | Sets the active page (`0..7`) and column (`0..127`) |
| `clear()` | Clears the entire display buffer and resets the cursor to `(0, 0)` |
| `on()` / `off()` | Turns the OLED panel on or off |
| `invert(enabled)` | Inverts display colors (`1` for inverted, `0` for normal) |
| `set_contrast(value)` | Adjusts screen brightness/contrast (`0..255`) |

### `servo`

A software PWM servo motor driver (`Servo(pin)`).

| Method | Description |
|---|---|
| `write(angle)` | Clamps `angle` to `0..180` degrees and drives the servo to that position |
| `refresh(angle)` | Sends a single PWM refresh pulse for the given `angle` (`0..180`) |
| `read_angle()` | Returns the last written servo angle (`int`) |

### `ultrasonic`

An HC-SR04 ultrasonic distance sensor driver (`Ultrasonic(trig, echo)`).

| Method | Description |
|---|---|
| `distance_cm()` | Measures distance in centimeters (`float`), or returns `-1.0` on timeout |
| `distance_inch()` | Measures distance in inches (`float`), or returns `-1.0` on timeout |
| `is_closer_than(limit_cm)` | Returns `true` if an object is detected within `limit_cm` centimeters |

### `dht`

A temperature and humidity sensor driver (`DHT(pin, sensor_type)`) supporting both **DHT11** (`11`) and **DHT22** (`22`) single-wire protocols.

| Method | Description |
| :--- | :--- |
| `read_sensor()` | Polls the sensor, verifies the 40-bit checksum, and returns `true` on success or `false` on timeout/error |
| `get_temperature()` | Returns the last measured temperature in degrees Celsius (`float`) |
| `get_humidity()` | Returns the last measured relative humidity percentage (`float`) |

### `motor`

A dual-driver motor control library providing `DCMotor(in1, in2, en)` for H-bridge drivers (L298N/L293D) and `StepperMotor(p1, p2, p3, p4)` for 4-wire stepper motors.

| Method | Description |
| :--- | :--- |
| `forward(speed)` | *(DCMotor)* Drives the motor forward at a clamped PWM speed (`0..255`) |
| `backward(speed)` | *(DCMotor)* Drives the motor in reverse at a clamped PWM speed (`0..255`) |
| `stop()` | *(DCMotor)* Coasts the motor to a stop by cutting power to all pins |
| `brake()` | *(DCMotor)* Actively brakes the motor by shorting both motor terminals |
| `set_speed_delay(delay_ms)` | *(StepperMotor)* Sets the inter-step delay in milliseconds (`> 1`) |
| `step(steps)` | *(StepperMotor)* Rotates the motor by a signed number of steps (positive for CW, negative for CCW) |
| `release()` | *(StepperMotor)* De-energizes all coils to prevent idle heating |

### `mpu6050`

A 6-axis accelerometer and gyroscope driver (`MPU6050(sda, scl)`) built natively on top of Mello's `i2c` and `math` modules.

| Method | Description |
| :--- | :--- |
| `wake_up()` | Wakes the MPU6050 from sleep mode by clearing the `PWR_MGMT_1` register |
| `update()` | Reads and scales all 14 accelerometer and gyroscope bytes in a single I2C burst |
| `get_accel_x()` / `get_accel_y()` / `get_accel_z()` | Returns linear acceleration in **g** (`±2g` default range) |
| `get_gyro_x()` / `get_gyro_y()` / `get_gyro_z()` | Returns angular velocity in **degrees/sec** (`±250°/s` default range) |
| `get_tilt_x()` / `get_tilt_y()` | Returns approximate pitch and roll tilt angles in degrees (`-90.0` to `+90.0`) |

### `platform`

A runtime hardware architecture detection library written natively in Mello, allowing drivers to adapt automatically between 16-bit AVR and 32-bit ESP32 microcontrollers.

| Function | Description |
|---|---|
| `is_esp32()` | Returns `true` if running on a 32-bit ESP32 target |
| `is_avr()` | Returns `true` if running on a 16-bit AVR (Arduino Uno/Nano) target |
| `get_name()` | Returns `"ESP32"` or `"AVR"` as a string |
| `get_adc_max()` | Returns the board's maximum ADC resolution (`4095` for ESP32, `1023` for AVR) |

### `joystick`

A dual-axis analog joystick driver (`Joystick(vrx, vry, sw)`) with automatic center calibration, deadzone filtering, and cross-platform ADC scaling via `platform`.

| Method | Description |
|---|---|
| `calibrate()` | Captures the resting center values for both X and Y axes |
| `set_deadzone(dz)` | Sets the neutral deadzone threshold around the center position |
| `get_x()` / `get_y()` | Returns calibrated, deadzone-filtered axis positions scaled from `-100` to `+100` |
| `read_raw_x()` / `read_raw_y()` | Returns raw ADC readings (`0..1023` on AVR, `0..4095` on ESP32) |
| `is_up()` / `is_down()` / `is_left()` / `is_right()` | Directional helper methods returning `true` when pushed past 50% |
| `is_pressed()` | Returns `true` when the built-in push button (`SW`) is pressed |

### `gps`

A lightweight NMEA 0183 GPS receiver driver (`GPS(rx)`) with built-in software serial (9600 baud) and zero-allocation streaming parser for `$GPRMC` / `$GNRMC` and `$GPGGA` / `$GNGGA` sentences.

| Method | Description |
| :--- | :--- |
| `update()` | Polls incoming NMEA bytes and returns `true` when a valid location fix is updated |
| `has_fix()` | Returns `true` if the GPS module currently has a valid satellite fix |
| `get_lat()` | Returns latitude in decimal degrees (`float`) |
| `get_lon()` | Returns longitude in decimal degrees (`float`) |
| `get_speed_kmh()` | Returns ground speed in kilometers per hour (`float`) |
| `get_altitude()` | Returns altitude above mean sea level in meters (`float`) |
| `get_satellites()` | Returns the number of tracked satellites in view (`int`) |