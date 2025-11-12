#include "driver/ext_driver_base.hpp"
#include "ext_modbus_comp.hpp"
#include "driver/comms/ext_driver_comms_utils.hpp"
#include "driver/utils/ext_driver_utils.hpp"

// declaration for extern variable



int returnMs = 2000;

// @COMPONENT("ModbusSerialNetwork", "Modbus Serial Network object")
// @INPUT("enable", "bool", default=True)
// @OUTPUT("faultCause", "string", default="")
// @INPUT("port", "string", default="COM1", readonly=True )
// @INPUT("baudRate", "int", default=9600, choices="baud300:300,baud600:600,baud1200:1200,baud2400:2400,baud9600:9600,baud19200:19200,baud38400:38400")
// @INPUT("parity", "int", default=0, choices="none:0,odd:1,even:2")
// @INPUT("stopBit", "int", default=0, choices="one:0,two:2")
// @INPUT("pingFreqMs", "int", default=30000)
REGISTER(ModbusSerialNetwork);
bool ModbusSerialNetwork::instantiate(){

  // stratup the driver
  ModbusSerialDriver* driverPtr = getModbusSerialDriver();
  if(driverPtr){
    driverPtr->setPingFreq(30000);
    driverPtr->networkInit();
  driverPtr->onStart();
  }
  return true;
}

int ModbusSerialNetwork::evaluate(){
  // check if enable changed
  if(getProperty("pingFreqMs")->isUpdated()){
    ModbusSerialDriver* driverPtr = getModbusSerialDriver();
    if(driverPtr){
      driverPtr->setPingFreq(30000);
    }
  }
  else if(getProperty("baudRate")->isUpdated() || getProperty("parity")->isUpdated()){
    ModbusSerialDriver* driverPtr = getModbusSerialDriver();
    if(driverPtr){
      int baud = INPUT("baudRate").asInt();
      int parity = INPUT("parity").asInt();

      driverPtr->updateConfig(baud, parity);
    }
  }

  return returnMs;
}

ModbusSerialDriver* ModbusSerialNetwork::getModbusSerialDriver(){
  return driver_.get();
}

bool ModbusSerialNetwork::getEnable(){
  FlexValue enable = INPUT("enable");
  if(enable.isBool()){
    return enable.asBool();
  }

  return false;
}

// function to handle device updates
void ModbusSerialNetwork::updateDevice(const ModbusData* pjbusdata){
  std::vector<IDevice*> devs = getDevices();

  for (IDevice* device_ptr : devs) {
    if (device_ptr && (instanceOf<ModbusSerialDevice>(device_ptr))) {
      ModbusSerialDevice* modbusSerialDev = (ModbusSerialDevice*)device_ptr;
      if(modbusSerialDev->getSlaveAddr() == pjbusdata->slaveAddress){
        modbusSerialDev->updatePoint(pjbusdata);
      }
    }
  }
}

int ModbusSerialNetwork::getPingFreqMs(){
  return INPUT("pingFreqMs").asInt();
}


// @COMPONENT("ModbusSerialDevice", "Modbus Serial Device object")
// @INPUT("slaveAddr", "int", default=1)
// @ACTION("ping")
REGISTER(ModbusSerialDevice);
ModbusSerialDevice::ModbusSerialDevice(std::shared_ptr<IComponentData> comp_data)
      : IDevice(comp_data)
  {
  }

ModbusSerialDevice::~ModbusSerialDevice(){
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driver_ptr = net->getModbusSerialDriver();

    if(driver_ptr){
      // retgister itself for polling
      driver_ptr->unregisterPing((Pingable*)this);
      // driver_ptr->unregisterPoll(PollRate::Normal,(Pollable*)this);
    }
  }
}

int ModbusSerialDevice::evaluate(){
  return returnMs;
}

bool ModbusSerialDevice::instantiate() {
  IDevice::instantiate(); // to make sure the previous implementation is called

  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driver_ptr = net->getModbusSerialDriver();

    if(driver_ptr){
      // retgister itself for polling
      driver_ptr->registerPing((Pingable*)this);
      // driver_ptr->registerPoll(PollRate::Normal,(Pollable*)this);
    }
  }

  return true;
}

void ModbusSerialDevice::updatePoint(const ModbusData* modbusdata){
  // TODO: update point value
  std::vector<IPoint*> points = getPoints();

  for (IPoint* point_ptr : points) {
    if (point_ptr && instanceOf<ModbusPoint>(point_ptr)) {
      ModbusPoint* modbusPoint = (ModbusPoint*)point_ptr;
      if(modbusPoint->isPointMatch(modbusdata)){
        modbusPoint->updatePoint(modbusdata);
      }
    }
  }
}

int ModbusSerialDevice::getSlaveAddr(){
  FlexValue slaveAddr = INPUT("slaveAddr");
  return slaveAddr.asInt();
}

asio::error_code ModbusSerialDevice::doPing() {
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driverPtr = net->getModbusSerialDriver();

    if(driverPtr){
      int slaveAddr = getSlaveAddr();
      int pingFreq = net->getPingFreqMs();
      
      std::future pingReq = driverPtr->sendRequest(modbushandler::getPingPacket(slaveAddr),
        [this,net](const std::vector<std::unique_ptr<ProtoData>>& protodatas) { // response call back don't do anything now
          if (!protodatas.empty()) {
            // trigger core to update the output on wiresheet
          }
          
          std::cout << "ModbusSerialDevice ping ok" << std::endl;
          this->pingOk();
        }, 
        [this,slaveAddr](const ProtoData* reqData, const std::vector<std::unique_ptr<ProtoData>>& modbusdatas, const ProtoData* modbusdata) mutable { // this is the ResponseFilter
          // do a trick here to get the start address from reqData
          // as modbus response doesn't contain these info
          bool isResponse = ((ModbusData*)modbusdata)->isCorrectDevice(slaveAddr);

          if(isResponse){
            ModbusData* modReqData = (ModbusData*)reqData;
            ModbusData* modRespData = (ModbusData*)modbusdata;

            // copy over some of the request info, for response processing purpose
            modRespData->startAddress = modReqData->startAddress;
            modRespData->numOfRegs = modReqData->numOfRegs;
          }


          return isResponse;
        },
        [this](const std::error_code& write_ec, std::size_t bytes_transferred) {
          // Using this->getPJBusDriver() assuming it's part of the actual class design
          // For this mock, pjbusDriverInstance is used directly.
          modbushandler::writeCb(write_ec, bytes_transferred);
        },
        1000,// 1000 ms timeout
        [this](const ProtoData* reqData, const std::error_code& ec) {
          modbushandler::errorCb(reqData,ec);
          this->pingFailed(ec.message());
          std::cout << "ModbusSerialDevice ping failed" << std::endl;
        });
    }
  }
  return std::error_code();
}

ModbusSerialNetwork* ModbusSerialDevice::getModbusSerialNetwork(){
  INetwork* net = getNetwork();

  if(net){
    if(instanceOf<ModbusSerialNetwork>(net)) return (ModbusSerialNetwork*)net;
  }

  return nullptr;
}

// @COMPONENT("ModbusPointDevExt", "Modbus Srial Point Device Extension Object")
REGISTER(ModbusPointDevExt);


// Modbus Point
bool ModbusPoint::instantiate() {
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driver_ptr = net->getModbusSerialDriver();

    if(driver_ptr){
      // retgister itself for polling
      driver_ptr->registerPoll(PollRate::Normal,(Pollable*)this);
    }
  }
  return true;
}

int ModbusPoint::evaluate(){
  return returnMs;
}

bool ModbusPoint::isPointMatch(const ModbusData* modbusData){
  //TODO : to modify to match multiple registers scenario
  int pointType = getPointType();
  int pointAddr = getPointAddr();

  return modbusData->isCorrectRegister(pointType, pointAddr);
}


ModbusSerialNetwork* ModbusPoint::getModbusSerialNetwork(){
  ModbusSerialDevice* dev = getModbusSerialDevice();

  if(dev){
    ModbusSerialDevice* modbusdev = (ModbusSerialDevice*)dev;
    return modbusdev->getModbusSerialNetwork();
  }
  
  return nullptr;
}

ModbusSerialDevice* ModbusPoint::getModbusSerialDevice(){
  IDevice* dev = getDevice();

  if(dev){
    if(instanceOf<ModbusSerialDevice>(dev)) return (ModbusSerialDevice*)dev;
  }

  return nullptr;
}

int ModbusPoint::getPointAddr(){
  return INPUT("pointAddr").asInt();
}

void ModbusPoint::sendWriteSingle(ModbusFunctionCode functionCode, uint16_t value){
  ModbusSerialDevice* dev = getModbusSerialDevice();
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driverPtr = net->getModbusSerialDriver();

    if(driverPtr){
      int slaveAddr = dev->getSlaveAddr();
      int pntAddr = getPointAddr();

      if(slaveAddr <= 0) return; // valid slaveAddr > 0
      if(pntAddr < 0) return; // valid point address start from 0

      // only Input point type need to write IO
      std::future writeReq = driverPtr->sendRequest(modbushandler::getWriteSinglePacket(slaveAddr, functionCode, pntAddr,value),
      [this](const std::vector<std::unique_ptr<ProtoData>>& protodatas) {
        if (!protodatas.empty()) {
          const ModbusData* modbusdata = (ModbusData*)protodatas[0].get(); // Access via index
          std::cout << "sendWriteSingle response : " << modbusdata->toString() << std::endl;
        }
      }, // no write response needed for now 
      [this,slaveAddr,pntAddr,functionCode,value](const ProtoData* reqData, const std::vector<std::unique_ptr<ProtoData>>& modbusdatas, const ProtoData* modbusdata) mutable { // this is the ResponseFilter
        return ((ModbusData*)modbusdata)->isCorrectResponse(slaveAddr,enum2Int(functionCode));
      },
      [this](const std::error_code& write_ec, std::size_t bytes_transferred) {
        // Using this->getPJBusDriver() assuming it's part of the actual class design
        // For this mock, pjbusDriverInstance is used directly.
        modbushandler::writeCb(write_ec, bytes_transferred);
      },
      1000,// 1000 ms timeout
      [this](const ProtoData* reqData, const std::error_code& ec) {
        modbushandler::errorCb(reqData,ec);
      });
    }
  }
}

void ModbusPoint::sendReadRegister(ModbusFunctionCode functionCode, int numOfRegs, ReadRegisterCallback callback){
  ModbusSerialDevice* dev = getModbusSerialDevice();
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driverPtr = net->getModbusSerialDriver();

    if(driverPtr){
      int slaveAddr = dev->getSlaveAddr();
      int pntAddr = getPointAddr();

      if(slaveAddr <= 0) return; // valid slaveAddr > 0
      if(pntAddr < 0) return; // valid point address start from 0

      // only Input point type need to write IO
      std::future writeReq = driverPtr->sendRequest(modbushandler::getReadPacket(slaveAddr, functionCode, pntAddr, numOfRegs),
      [this, callback = std::move(callback)](const std::vector<std::unique_ptr<ProtoData>>& protodatas) {
        if (!protodatas.empty()) {
          const ModbusData* modbusdata = (ModbusData*)protodatas[0].get(); // Access via index

          if(callback) callback(modbusdata);
          std::cout << "sendReadRegister response : " << modbusdata->toString() << std::endl;
        }
      }, // no write response needed for now 
      [this,slaveAddr,pntAddr,functionCode](const ProtoData* reqData, const std::vector<std::unique_ptr<ProtoData>>& modbusdatas, const ProtoData* modbusdata) { // this is the ResponseFilter
        ModbusData* modReqData = (ModbusData*)reqData;
        ModbusData* modRespData = (ModbusData*)modbusdata;

        bool isResponse = ((ModbusData*)modbusdata)->isCorrectResponse(slaveAddr,enum2Int(functionCode));

        if(isResponse){
          ModbusData* modReqData = (ModbusData*)reqData;
          ModbusData* modRespData = (ModbusData*)modbusdata;

          // copy over some of the request info, for response processing purpose
          // read register response doesn't has address info
          modRespData->startAddress = modReqData->startAddress;
          modRespData->numOfRegs = modReqData->numOfRegs;
        }

        return isResponse;
      },
      [this](const std::error_code& write_ec, std::size_t bytes_transferred) {
        // Using this->getPJBusDriver() assuming it's part of the actual class design
        // For this mock, pjbusDriverInstance is used directly.
        modbushandler::writeCb(write_ec, bytes_transferred);
      },
      1000,// 1000 ms timeout
      [this](const ProtoData* reqData, const std::error_code& ec) {
        modbushandler::errorCb(reqData,ec);
      });
    }
  }
}

void ModbusPoint::sendWriteMultipleRegister(int numOfRegs, const std::vector<uint16_t>& values){
  ModbusSerialDevice* dev = getModbusSerialDevice();
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driverPtr = net->getModbusSerialDriver();

    if(driverPtr){
      int slaveAddr = dev->getSlaveAddr();
      int pntAddr = getPointAddr();
      int numOfRegs = values.size();


      if(slaveAddr <= 0) return; // valid slaveAddr > 0
      if(pntAddr < 0) return; // valid point address start from 0

      // only Input point type need to write IO
      std::future writeReq = driverPtr->sendRequest(modbushandler::getWriteMultipleRegistersPacket(slaveAddr, pntAddr, numOfRegs, values),
      [this](const std::vector<std::unique_ptr<ProtoData>>& protodatas) {
        if (!protodatas.empty()) {
          const ModbusData* modbusdata = (ModbusData*)protodatas[0].get(); // Access via index
          std::cout << "sendWriteMultipleRegister response : " << modbusdata->toString() << std::endl;
        }
      }, // no write response needed for now 
      [this,slaveAddr,pntAddr](const ProtoData* reqData, const std::vector<std::unique_ptr<ProtoData>>& modbusdatas, const ProtoData* modbusdata) { // this is the ResponseFilter
        ModbusData* modReqData = (ModbusData*)reqData;
        ModbusData* modRespData = (ModbusData*)modbusdata;


        // write multiple register doesn't need to copy request info
        // the response itself has it
        return (
          modRespData->isCorrectResponse(slaveAddr,enum2Int(ModbusFunctionCode::WriteMultipleRegisters))
          && (modReqData->startAddress == modRespData->startAddress)
          && (modReqData->numOfRegs == modRespData->numOfRegs)
        );
      },
      [this](const std::error_code& write_ec, std::size_t bytes_transferred) {
        modbushandler::writeCb(write_ec, bytes_transferred);
      },
      1000,// 1000 ms timeout
      [this](const ProtoData* reqData, const std::error_code& ec) {
        modbushandler::errorCb(reqData,ec);
      });
    }
  }
}


// convenient access for write register coil & holding
void ModbusPoint::sendWriteCoil(bool value){
  sendWriteSingle(ModbusFunctionCode::WriteSingleCoil, value ? 0xFF00 : 0x0000);
}

void ModbusPoint::sendWriteRegister(uint16_t value){
  sendWriteSingle(ModbusFunctionCode::WriteSingleRegister, value);
}


// @COMPONENT("ModbusCoilPoint", "Modbus Coil point object")
// @OUTPUT("out", "bool", default=False)
// @INPUT("pointAddr", "int", default=0)
// @INPUT("in", "bool", default=False)
REGISTER(ModbusCoilPoint);
void ModbusCoilPoint::updatePoint(const ModbusData* modbusdata){
  if(isPointMatch(modbusdata)){
    
    updatePropertyValue("out", modbusdata->getCoilStatus(getPointAddr()));

    // trigger core to update the output on wiresheet
    ModbusSerialNetwork* net = getModbusSerialNetwork();
    triggerEvaluate(getAppDataRequester(), net->getIOContext(), data()->getIComponent());
  }
}

int ModbusCoilPoint::evaluate(){
  // inherit parent changes handler
  ModbusPoint::evaluate();
  // TODO: change to Modbus
  // custom evaluate
  if(getProperty("in")->isUpdated()){
    if(getLastIn() != getIn()){
      sendWriteCoil(getIn());
    }

    lastIn = getIn();
  }

  return returnMs;
}

bool ModbusCoilPoint::getIn(){
  FlexValue in = INPUT("in");
  return in.asBool();
}

bool ModbusCoilPoint::getLastIn(){
  return lastIn;
}

int ModbusCoilPoint::getPointType(){
  return enum2Int(ModbusPointType::Coil);
}

// @COMPONENT("ModbusHoldings", "Modbus Holdings Register point object")
// @OUTPUT("out", "float", default=0.0)
// @INPUT("isForceMultiple", "bool", default=False)
// @INPUT("pointAddr", "int", default=0)
// @INPUT("dataType", "int", default=0, choices="UnsignedInt:0,UnsignedLong:1,SignedInt:2,SignedLong:3,Float:4,Unsigned64Long:5,Signed64Long:6,Double:7")
// @INPUT("in", "float", default=0.0)
REGISTER(ModbusHoldings);
void ModbusHoldings::updatePoint(const ModbusData* modbusdata){
  if(isPointMatch(modbusdata)){

    ModbusDataType dataType = (ModbusDataType)INPUT("dataType").asInt();
    switch (dataType) {
      case ModbusDataType::unsignedIntType:
        updatePropertyValue("out", (double)modbusdata->getUnsignedInt(getPointAddr()));
        break;
      case ModbusDataType::unsignedLongType:
        updatePropertyValue("out", (double)modbusdata->getUnsignedLong(getPointAddr()));
        break;
      case ModbusDataType::signedIntType:
        updatePropertyValue("out", (double)modbusdata->getSignedInt(getPointAddr()));
        break;
      case ModbusDataType::signedLongType:
        updatePropertyValue("out", (double)modbusdata->getSignedLong(getPointAddr()));
        break;
      case ModbusDataType::floatType:
        updatePropertyValue("out", (double)modbusdata->getFloat(getPointAddr()));
        break;
      case ModbusDataType::unsigned64LongType:
        updatePropertyValue("out", (double)modbusdata->getUnsigned64Long(getPointAddr()));
        break;
      case ModbusDataType::signed64LongType:
        updatePropertyValue("out", (double)modbusdata->getSigned64Long(getPointAddr()));
        break;
      case ModbusDataType::doubleType:
        updatePropertyValue("out", modbusdata->getDouble(getPointAddr()));
        break;
      default:
        updatePropertyValue("out", 0.0);
        break;
    }

    // trigger core to update the output on wiresheet
    ModbusSerialNetwork* net = getModbusSerialNetwork();
    triggerEvaluate(getAppDataRequester(), net->getIOContext(), data()->getIComponent());
  }
}

int ModbusHoldings::evaluate(){
  // inherit parent changes handler
  ModbusPoint::evaluate();
  // TODO: change to Modbus
  // custom evaluate
  if(getProperty("in")->isUpdated()){
    if(getLastIn() != getIn()){
      processWrite();
    }

    lastIn = getIn();
  }

  return returnMs;
}

double ModbusHoldings::getIn(){
  FlexValue in = INPUT("in");
  return in.asDouble();
}

double ModbusHoldings::getLastIn(){
  return lastIn;
}

void ModbusHoldings::processWrite(){
  ModbusSerialDevice* dev = getModbusSerialDevice();
  ModbusSerialNetwork* net = getModbusSerialNetwork();

  if(net){
    ModbusSerialDriver* driverPtr = net->getModbusSerialDriver();

    if(driverPtr){
      int slaveAddr = dev->getSlaveAddr();
      int pntAddr = getPointAddr();

      if(slaveAddr <= 0) return; // valid slaveAddr > 0
      if(pntAddr < 0) return; // valid point address start from 0

      ModbusDataType dataType = (ModbusDataType)INPUT("dataType").asInt();
      double value = getIn();
      std::vector<uint16_t> valuesToSend;

      switch (dataType) {
        case ModbusDataType::unsignedIntType:
        case ModbusDataType::signedIntType:
          valuesToSend.push_back(static_cast<uint16_t>(value));
          break;
        case ModbusDataType::unsignedLongType:
        case ModbusDataType::signedLongType: {
          uint32_t val32 = static_cast<uint32_t>(value);
          valuesToSend.push_back(static_cast<uint16_t>((val32 >> 16) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>(val32 & 0xFFFF));
          break;
        }
        case ModbusDataType::floatType: {
          float valFloat = static_cast<float>(value);
          uint32_t floatBits = *reinterpret_cast<uint32_t*>(&valFloat);
          valuesToSend.push_back(static_cast<uint16_t>((floatBits >> 16) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>(floatBits & 0xFFFF));
          break;
        }
        case ModbusDataType::unsigned64LongType:
        case ModbusDataType::signed64LongType: {
          uint64_t val64 = static_cast<uint64_t>(value);
          valuesToSend.push_back(static_cast<uint16_t>((val64 >> 48) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>((val64 >> 32) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>((val64 >> 16) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>(val64 & 0xFFFF));
          break;
        }
        case ModbusDataType::doubleType: {
          double valDouble = value;
          uint64_t doubleBits = *reinterpret_cast<uint64_t*>(&valDouble);
          valuesToSend.push_back(static_cast<uint16_t>((doubleBits >> 48) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>((doubleBits >> 32) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>((doubleBits >> 16) & 0xFFFF));
          valuesToSend.push_back(static_cast<uint16_t>(doubleBits & 0xFFFF));
          break;
        }
        default:
          return; // Should not happen
      }

      if(isForceMultiple()) sendWriteMultipleRegister(valuesToSend.size(), valuesToSend);
      else{
        for(uint16_t val : valuesToSend){
          sendWriteRegister(val);
        }
      }
    }
  }
}

void ModbusHoldings::doPoll(){
  sendReadRegister(ModbusFunctionCode::ReadHoldingRegisters, 1,
    [this](const ModbusData* modbusdata) { this->updatePoint(modbusdata); }
  );
}

int ModbusHoldings::getPointType(){
  return enum2Int(ModbusPointType::HoldingRegs);
}

bool ModbusHoldings::isForceMultiple(){
  return INPUT("isForceMultiple").asBool();
}


CREATE_EXTENSION(driverExtension)