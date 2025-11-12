#ifndef EXT_MODBUS_H
#define EXT_MODBUS_H

#include "driver/ext_driver.hpp"
#include "driver/ping/ext_driver_ping.hpp"
#include "protocol/ext_modbus_protocol.hpp"
#include "driver/comms/ext_driver_serial.hpp"
#include "driver/poll/ext_driver_poll.hpp"

// class forwarding to deal with circular dependencies
class ModbusSerialNetwork;

using namespace iodriver;

// template <typename AsyncWriteStream>
class ModbusSerialDriver : public IDriver{
public:
  ModbusSerialDriver(asio::io_context& io_context,
                    const SerialPortConfig& portConfig,
                    std::shared_ptr<SerialComm> serialcomm,
                    std::shared_ptr<ModbusProtocol> protocol_handler,
                    ModbusSerialNetwork* network)
    : IDriver(io_context, serialcomm, protocol_handler,(INetwork*) network),
      // pingControl_(io_context),
      portConfig_(portConfig),
      serialcomm_(serialcomm){}

  ~ModbusSerialDriver(){}


  // void start() override;
  // void stop(std::shared_ptr<std::promise<void>> stop_promise = nullptr) override;

  void initPing(asio::io_context& io_context) override;
  void initPoll(asio::io_context& io_context) override;

  void writeCb(const std::error_code& ec, std::size_t /*bytes_transferred*/);

  ModbusSerialNetwork* getModbusSerialNetwork();


  // serial comm config
  void setBaudRate(int baudRate);
  void updateConfig(int baudRate,int parity);

protected:



  std::shared_ptr<SerialComm> serialcomm_;
  SerialPortConfig portConfig_;
};

#endif // EXT_MODBUS_H