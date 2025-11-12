#ifndef EXT_MODBUS_COMP_H
#define EXT_MODBUS_COMP_H

#include "interface/extInterfaces.h"
#include "protocol/ext_modbus_protocol.hpp"
#include "driver/ext_driver_comp.hpp"
#include "driver/comms/ext_driver_comm_pjbus.hpp"
#include "ext_modbus.hpp"
#include "config.hpp"
#include "define/defines.hpp"
#include "interface/iLogger.hpp"
#include "protocol/ext_modbus_protocol_handlers.hpp"
#include "driver/comms/ext_driver_comm_portsService.hpp"
#include "driver/poll/ext_driver_poll.hpp"

using ReadRegisterCallback = std::function<void(const ModbusData* modbusdata)>;

class ModbusSerialNetwork : public INetwork{
public:
  explicit ModbusSerialNetwork(std::shared_ptr<IComponentData> comp_data)
      : INetwork(comp_data),
        portConfig_(),
        startupDelayTimer(io_context_)
  {
    try{
      serialcomm_ = std::make_shared<SerialComm>(io_context_,data(),"COM1",portConfig_);  // fixed to COM1 first
      modbusHandler_ = std::make_shared<ModbusProtocol>();
      driver_ = std::make_shared<ModbusSerialDriver>(io_context_, portConfig_,serialcomm_,modbusHandler_,this);

      // need to set the idriver_
      idriver_ = driver_;
    }
    catch(const std::out_of_range& e) {
      // pjbusConfig not found
  updatePropertyValue("faultCause", "Unable to initialize PJBusDriver");
    }
  }

  ~ModbusSerialNetwork(){
    if(driver_){
      driver_->onStop();
    }
  }

  bool instantiate() override;

  int evaluate() override;

  ModbusSerialDriver* getModbusSerialDriver();

  // function to handle device updates
  void updateDevice(const ModbusData* pjbusdata);

  int getPingFreqMs();

protected:
  // 
  bool getEnable();

  SerialPortConfig portConfig_;
  std::shared_ptr<SerialComm> serialcomm_;
  std::shared_ptr<ModbusProtocol> modbusHandler_;
  std::shared_ptr<ModbusSerialDriver> driver_;
  asio::steady_timer startupDelayTimer;

private:
  NameValuePairList sendDiscovery(const NameValuePairList& params);
};


class ModbusSerialDevice : public IDevice {
public:
  explicit ModbusSerialDevice(std::shared_ptr<IComponentData> comp_data);

  ~ModbusSerialDevice();

  // life cycle
  int evaluate() override;
  bool instantiate() override;

  // update handle
  void updatePoint(const ModbusData* pjbusdata);

  // ping & poll implementation
  asio::error_code doPing() override;

  // getter
  ModbusSerialNetwork* getModbusSerialNetwork();
  int getSlaveAddr();

protected:
  void triggerPntUpdate();
};

class ModbusPointDevExt : public IPointDevExt {
public:
  explicit ModbusPointDevExt(std::shared_ptr<IComponentData> comp_data)
      : IPointDevExt(comp_data)
  {}
};

class ModbusPoint : public IPoint, public Pollable {
public:
  explicit ModbusPoint(std::shared_ptr<IComponentData> comp_data)
      : IPoint(comp_data)
  {}

  ~ModbusPoint(){
  }

  int evaluate() override;
  bool instantiate() override;

  // void updatePoint(const PJBusData& pjbusdata);
  virtual void updatePoint(const ModbusData* modbusData) = 0;

  bool isPointMatch(const ModbusData* modbusData);

protected:
  ModbusSerialNetwork* getModbusSerialNetwork();
  ModbusSerialDevice* getModbusSerialDevice();
  virtual int getPointType() = 0;
  virtual int getPointAddr();

  virtual void sendWriteSingle(ModbusFunctionCode functionCode, uint16_t value);
  virtual void sendReadRegister(ModbusFunctionCode functionCode, int numOfRegs, ReadRegisterCallback callback = nullptr);
  virtual void sendWriteMultipleRegister(int numOfRegs, const std::vector<uint16_t>& values);

  // convenient access for write register coil & holding
  void sendWriteCoil(bool value);
  void sendWriteRegister(uint16_t value);
};

class ModbusCoilPoint : public ModbusPoint { // writable bool
public:
  explicit ModbusCoilPoint(std::shared_ptr<IComponentData> comp_data)
      : ModbusPoint(comp_data)
  {}

  int evaluate() override;
  void updatePoint(const ModbusData* modbusdata) override;

  bool getIn();
  bool getLastIn();

protected:
  int getPointType() override;

private:
  bool lastIn = false;
};

class ModbusHoldings : public ModbusPoint {
public:
  explicit ModbusHoldings(std::shared_ptr<IComponentData> comp_data)
      : ModbusPoint(comp_data)
  {}

  int evaluate() override;
  void updatePoint(const ModbusData* modbusdata) override;

  double getIn();
  double getLastIn();

  void doPoll() override;


protected:
  int getPointType() override;
  bool isForceMultiple();

private:
  void processWrite();
  double lastIn = 0.0;
};

#endif // EXT_MODBUS_COMP_H