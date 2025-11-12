#include "ext_modbus.hpp"
#include "ext_modbus_comp.hpp"
#include <sys/wait.h>
#include "protocol/ext_modbus_protocol_const.hpp"


void ModbusSerialDriver::initPing(asio::io_context& io_context){
  pingControl_ = std::make_shared<IPing>(io_context);
  pingControl_->start();
}

void ModbusSerialDriver::initPoll(asio::io_context& io_context){
  // used for device here to trigger periodic point trigger
  pollControl_ = std::make_shared<IPoll>(io_context);
  pollControl_->start();
}

ModbusSerialNetwork* ModbusSerialDriver::getModbusSerialNetwork(){
  INetwork* net = getNetwork();

  if(net && instanceOf<ModbusSerialNetwork>(net)) return (ModbusSerialNetwork*) net;

  return nullptr;
}

void ModbusSerialDriver::writeCb(const std::error_code& ec, std::size_t bytes_transferred) {
  // Assumed to be called within the strand
  if (state_ != State::Connected) return;

  if (ec) {
      std::cerr << "Write error: " << ec.message() << std::endl;
      // Handle write error, potentially disconnect and report
      state_ = State::Stopped; // Or 'Disconnected' state

      INetwork* network = getModbusSerialNetwork();

      if(network) connection_->disconnect();
      protocol_handler_->onDisconnected();
      // TODO: Reconnection logic?
  } else {
      // Write successful
      // std::cout << "Wrote " << bytes_transferred << " bytes successfully." << std::endl;
  }
}

void ModbusSerialDriver::setBaudRate(int baudRate){
  portConfig_.baud_rate = baudRate;
  serialcomm_->updateConfig(portConfig_);
}

void ModbusSerialDriver::updateConfig(int baudRate,int parity){
  portConfig_ = {
    (unsigned int)baudRate,
    asio::serial_port_base::flow_control(asio::serial_port_base::flow_control::none),
    asio::serial_port_base::parity(static_cast<asio::serial_port_base::parity::type>(parity)),
    asio::serial_port_base::stop_bits(asio::serial_port_base::stop_bits::one),
    8
  };
  serialcomm_->updateConfig(portConfig_);
}