#ifndef EXT_MODBUS_PROTOCOL_ENUM_H
#define EXT_MODBUS_PROTOCOL_ENUM_H

#include <cstdint>
#include <optional>

enum class ModbusFunctionCode : uint8_t {
  ReadCoils = 0x01,
  ReadDiscreteInputs = 0x02,
  ReadHoldingRegisters = 0x03,
  ReadInputRegisters = 0x04,
  WriteSingleCoil = 0x05,
  WriteSingleRegister = 0x06,
  WriteMultipleCoils = 0x0F,
  WriteMultipleRegisters = 0x10,
  // ReadWriteMultipleRegisters = 0x17,
  // MaskWriteRegister = 0x16,
  // ReadFIFOQueue = 0x18,
  // Exception codes are function code + 0x80
  ExceptionOffset = 0x80
};

enum class ModbusExceptionCode : uint8_t {
  IllegalFunction = 0x01,
  IllegalDataAddress = 0x02,
  IllegalDataValue = 0x03,
  SlaveDeviceFailure = 0x04,
  Acknowledge = 0x05,
  SlaveDeviceBusy = 0x06,
  MemoryParityError = 0x08,
  GatewayPathUnavailable = 0x0A,
  GatewayTargetDeviceFailedToRespond = 0x0B
};

enum class ModbusPointType : uint8_t {
  Coil          = 0x01,
  DiscreetInput = 0x02,
  HoldingRegs   = 0x03,
  InputRegs     = 0x04
};

std::optional<ModbusPointType> getModbusPointTypeEnum(int value);

enum class ModbusDataType : uint8_t {
  unsignedIntType,
  unsignedLongType,
  signedIntType,
  signedLongType,
  floatType,
  
  unsigned64LongType,
  signed64LongType,
  doubleType
};

std::optional<ModbusDataType> getModbusDataTypeEnum(int value);

#endif // EXT_MODBUS_PROTOCOL_ENUM_H