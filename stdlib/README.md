# Mello Programming Language

## Standard Library (`use`)

Mello ships with a standard library written in Mello itself. Import a module with `use`:

```python
use math
use random

fn start():
    random.seed_random(42)

    c = math.clamp(15, 0, 10)
    randomNumber = random.random_range(1, 6)

    serial.println(c)              # 10
    serial.println(randomNumber)   # pseudo-random number from 1 to 6
```

### `math`

| Function | Description |
|---|---|
| `absolute(x)` | Absolute value |
| `min_value(a, b)` / `max_value(a, b)` | Smaller / larger of two values |
| `clamp(value, min, max)` | Limit `value` to the range `[min, max]` |
| `square(x)` / `cube(x)` | `x²` / `x³` |
| `power(base, exponent)` | `base` raised to a non-negative integer exponent |
| `factorial(n)` | `n!` (returns `1.0` for `n <= 1`) |
| `lerp(a, b, t)` | Linear interpolation between `a` and `b` |
| `degrees_to_radians(v)` / `radians_to_degrees(v)` | Angle conversion |
| `isclose(a, b, epsilon)` | `true` if `a` and `b` differ by at most `epsilon` |
| `sin(x)` | Get the sine of x |
| `cos(x)` | Get the cosine of x |
| `tan(x)` | Get the tan of x |
| `sqrt(x)` | Get the sqrt of x |

### `random`

A small, deterministic linear congruential generator (state in `0..4095`, light enough for an ATmega328P).

| Function | Description |
|---|---|
| `seed_random(seed)` | Set the generator state |
| `random_next()` | Next raw value in `0..4095` |
| `random_below(max_exclusive)` | Value in `0 .. max_exclusive-1` (returns `0` if `max_exclusive <= 0`) |
| `random_range(low, high)` | Value in `low .. high` inclusive (returns `low` if `high < low`) |

### `i2c` Protocol

A software I2C (Bit-Banging) protocol written natively in Mello.

| Function | Description |
|---|---|
| `begin(sda_pin, scl_pin)` | Sends the I2C Start condition (pulls SDA low while SCL is high) |
| `stop()` | Sends the I2C Stop condition (releases SDA while SCL is high) |
| `write_byte(byte_val)` | Transmits 8 bits MSB-first and returns `1` if ACK is received, or `0` if NACK |
| `read_byte(send_ack)` | Reads 8 bits MSB-first and sends an ACK (`1`) or NACK (`0`) bit |

### `spi` Protocol

A software SPI (Bit-Banging) protocol written natively in Mello. It provides full-duplex byte communication through GPIO pins, using a software-controlled clock signal.

| Method | Description |
|---|---|
| `set_speed(delay_us)` | Sets the software SPI clock delay. |
| `select(cs_pin)` | Configures the Chip Select pin as output and activates the device (LOW). |
| `deselect(cs_pin)` | Deactivates the selected device by setting Chip Select HIGH. |
| `transfer(data)` | Transmits one byte and simultaneously receives a byte. Returns the received byte (`int`). |
| `write_byte(data)` | Transmits a single byte and discards the received data. |
| `read_byte()` | Receives a byte by transmitting `0xFF` to generate clock pulses. |
| `write_bytes(buffer, length)` | Transmits multiple bytes from a buffer. Received bytes are discarded. |