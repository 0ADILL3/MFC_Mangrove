#include <Arduino.h>
#include <Wire.h>

class I2C_Scanner
{
  private:
    TwoWire *wire_;

  public:
    I2C_Scanner(TwoWire &wire = Wire) {wire_ = &wire;}

    void scan()
    {
      uint8_t count = 0;

      Serial.println("Scanning I2C...");

      for (uint8_t address = 1; address < 127; address++)
      {
        wire_->beginTransmission(address);
        uint8_t error = wire_->endTransmission();

        if (error == 0)
        {
          Serial.print("I2C device found at 0x");

          if (address < 16) {Serial.print("0");}

          Serial.println(address, HEX);

          count++;
        }
      }

      (count == 0) ? Serial.printf("No I2C devices found.\n") : Serial.printf("Found %d devices.\n", count);
    }

    bool is_connected(uint8_t address)
    {
      wire_->beginTransmission(address);
      return wire_->endTransmission() == 0;
    }
};