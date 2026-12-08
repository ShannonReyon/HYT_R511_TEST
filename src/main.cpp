#include <Arduino.h>
#include <Wire.h>
#include <driver/gpio.h>

constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr uint32_t I2C_FREQ = 10000;
constexpr uint8_t HYT_ADDR = 0x28;



// Decode a signed 32-bit little-endian value.
int32_t decodeSignedLE32(const uint8_t *bytes)
{
    const uint32_t bits =
        static_cast<uint32_t>(bytes[0]) |
        (static_cast<uint32_t>(bytes[1]) << 8) |
        (static_cast<uint32_t>(bytes[2]) << 16) |
        (static_cast<uint32_t>(bytes[3]) << 24);

    // Use wider arithmetic to handle negative values explicitly.
    const int64_t value =
        (bits & 0x80000000UL)
            ? static_cast<int64_t>(bits) - 4294967296LL
            : static_cast<int64_t>(bits);

    return static_cast<int32_t>(value);
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    if (!Wire.begin(SDA_PIN, SCL_PIN, I2C_FREQ))
    {
        Serial.println("Failed to initialize I2C.");

        while (true)
        {
            delay(1000);
        }
    }

    // Explicitly enable weak internal pull-ups for this temporary test.
    gpio_pullup_en(static_cast<gpio_num_t>(SDA_PIN));
    gpio_pullup_en(static_cast<gpio_num_t>(SCL_PIN));

    Wire.setTimeOut(50);

    Serial.println();
    Serial.println("========================");
    Serial.println("HYT I2C Address Test");
    Serial.println("SDA: 21, SCL: 22, Clock: 10 kHz");
    Serial.println("========================");
}

void loop()
{
    // Select the measurement data, following the reference driver.
    Wire.beginTransmission(HYT_ADDR);
    Wire.write(0x40);

    // false keeps the transaction open for a repeated START.
    const uint8_t error = Wire.endTransmission(false);

    if (error != 0)
    {
        Serial.printf(
            "Read command failed: I2C error %u\n",
            static_cast<unsigned>(error));

        delay(1000);
        return;
    }

    // Read eight bytes, then send STOP.
    const size_t received =
        Wire.requestFrom(HYT_ADDR, static_cast<size_t>(8), true);

    if (received != 8 || Wire.available() != 8)
    {
        Serial.printf(
            "Read failed: expected 8 bytes, received %u\n",
            static_cast<unsigned>(received));

        while (Wire.available())
        {
            Wire.read();
        }

        delay(1000);
        return;
    }

    uint8_t data[8];

    for (size_t i = 0; i < 8; ++i)
    {
        data[i] = static_cast<uint8_t>(Wire.read());
    }

  const int32_t humidityRaw = decodeSignedLE32(&data[0]);
  const int32_t temperatureRaw = decodeSignedLE32(&data[4]);

  const float humidityPercent =
      static_cast<float>(humidityRaw) / 256.0f;

  const float temperatureC =
      static_cast<float>(temperatureRaw) / 256.0f;

  Serial.printf(
      "Temperature: %.2f C  Humidity: %.2f %%RH\n",
      temperatureC,
      humidityPercent);

  Serial.println();
    delay(1000);
}