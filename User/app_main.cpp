#include "cdc_uart.hpp"
#include "ch32_gpio.hpp"
#include "ch32_timebase.hpp"
#include "ch32_uart.hpp"
#include "ch32_usb_dev.hpp"
#include "ch32_usb_fsdev.hpp"
#include "libxr.hpp"
#include "thread.hpp"

static uint8_t devfs_ep0_rx_buffer[8];
static uint8_t devfs_ep0_tx_buffer[8];
static uint8_t devfs_ep1_rx_buffer[128];
static uint8_t devfs_ep1_tx_buffer[128];
static uint8_t devfs_ep2_tx_buffer[16];

alignas(4) static uint8_t otgfs_ep0_buffer[64];
alignas(4) static uint8_t otgfs_ep1_buffer[128];
alignas(4) static uint8_t otgfs_ep2_buffer[128];

extern "C" void app_main()
{
  LibXR::CH32Timebase timebase;
  LibXR::PlatformInit(3, 1024);

  LibXR::CH32GPIO led(GPIOB, GPIO_Pin_2);
  static uint8_t usart1_buffer[2][128];
  LibXR::CH32UART usart1(CH32_USART1, usart1_buffer[0], usart1_buffer[1], GPIOA,
                         GPIO_Pin_9, GPIOA, GPIO_Pin_10);

  static constexpr auto LANG_PACK_EN_US_DEVFS = LibXR::USB::DescriptorStrings::MakeLanguagePack(
      LibXR::USB::DescriptorStrings::Language::EN_US, "XRobot", "CDC DEVFS",
      "XRUSB-DEVFS-");
  static constexpr auto LANG_PACK_EN_US_OTGFS = LibXR::USB::DescriptorStrings::MakeLanguagePack(
      LibXR::USB::DescriptorStrings::Language::EN_US, "XRobot", "CDC OTGFS",
      "XRUSB-OTGFS-");

  static const LibXR::ConstRawData UID = {reinterpret_cast<void*>(0x1FFFF7E8), 12};

  using EPNumber = LibXR::USB::Endpoint::EPNumber;
  static LibXR::USB::CDCUart cdc_devfs(EPNumber::EP1, EPNumber::EP1, EPNumber::EP2);
  static LibXR::CH32USBDeviceFS usb_devfs(
      {{{devfs_ep0_rx_buffer, sizeof(devfs_ep0_rx_buffer)}, 8},
       {{devfs_ep1_rx_buffer, sizeof(devfs_ep1_rx_buffer)}, 64}},
      {{{devfs_ep0_tx_buffer, sizeof(devfs_ep0_tx_buffer)}, 8},
       {{devfs_ep1_tx_buffer, sizeof(devfs_ep1_tx_buffer)}, 64},
       {{devfs_ep2_tx_buffer, sizeof(devfs_ep2_tx_buffer)}, 16}},
      LibXR::USB::DeviceDescriptor::PacketSize0::SIZE_8, 0x1209, 0x0201, 0x0100,
      {&LANG_PACK_EN_US_DEVFS}, {{&cdc_devfs}}, UID);

  static LibXR::USB::CDCUart cdc_otgfs(EPNumber::EP1, EPNumber::EP1, EPNumber::EP2);
  static LibXR::CH32USBOtgFS usb_otgfs(
      {{otgfs_ep0_buffer, 64}, {otgfs_ep1_buffer, 64}, {nullptr, 0}},
      {{otgfs_ep0_buffer, 64},
       {otgfs_ep1_buffer + 64, 64},
       {otgfs_ep2_buffer, sizeof(otgfs_ep2_buffer)}},
      LibXR::USB::DeviceDescriptor::PacketSize0::SIZE_8, 0x1209, 0x0202, 0x0100,
      {&LANG_PACK_EN_US_OTGFS}, {{&cdc_otgfs}}, UID);

  usb_devfs.Init(false);
  usb_devfs.Start(false);
  usb_otgfs.Init(false);
  usb_otgfs.Start(false);
  LibXR::STDIO::read_ = cdc_devfs.Read.Port();
  LibXR::STDIO::write_ = cdc_devfs.Write.Port();

  while (true)
  {
    led.Write(true);
    LibXR::Thread::Sleep(200);
    led.Write(false);
    LibXR::Thread::Sleep(200);
  }
}
