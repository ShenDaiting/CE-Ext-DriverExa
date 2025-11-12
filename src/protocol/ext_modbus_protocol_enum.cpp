#include "ext_modbus_protocol_enum.hpp"

std::optional<ModbusPointType> getModbusPointTypeEnum(int value) {
  switch (value) {
    case 0x01: return ModbusPointType::Coil;
    case 0x02: return ModbusPointType::DiscreetInput;
    case 0x03: return ModbusPointType::HoldingRegs;
    case 0x04: return ModbusPointType::InputRegs;
    default: return std::nullopt;
  }
}

std::optional<ModbusDataType> getModbusDataTypeEnum(int value){
  switch (value) {
    case 0: return ModbusDataType::unsignedIntType;
    case 1: return ModbusDataType::unsignedLongType;
    case 2: return ModbusDataType::signedIntType;
    case 3: return ModbusDataType::signedLongType;
    case 4: return ModbusDataType::floatType;
    case 5: return ModbusDataType::unsigned64LongType;
    case 6: return ModbusDataType::signed64LongType;
    case 7: return ModbusDataType::doubleType;
    default: return std::nullopt;
  }
}