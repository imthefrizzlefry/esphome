#include <gtest/gtest.h>

#include <string>

#include "esphome/components/network/util.h"
#include "esphome/core/application.h"

#ifdef USE_HOST
#ifdef NETWORK_EXTERNAL_INTERFACE_COUNT

namespace esphome::network::testing {

class MockExternalNetworkInterface final : public ExternalNetworkInterface {
 public:
  bool connected{false};
  bool disabled{false};
  IPAddresses ips{};
  const char *use_address{nullptr};

  bool is_connected() const override { return this->connected; }
  bool is_disabled() const override { return this->disabled; }
  IPAddresses get_ip_addresses() override { return this->ips; }
  const char *get_use_address() const override { return this->use_address; }
};

class ExternalNetworkInterfaceTest : public ::testing::Test {
 protected:
  void SetUp() override { detail::external_interfaces.clear(); }
  void TearDown() override { detail::external_interfaces.clear(); }
};

TEST_F(ExternalNetworkInterfaceTest, RegistrationIdempotencyAndCapacity) {
  MockExternalNetworkInterface iface1;
  MockExternalNetworkInterface iface2;
  MockExternalNetworkInterface iface3;

  register_external_interface(nullptr);
  EXPECT_TRUE(detail::external_interfaces.empty());

  register_external_interface(&iface1);
  EXPECT_EQ(detail::external_interfaces.size(), 1u);

  // Re-registering the same pointer must not duplicate it.
  register_external_interface(&iface1);
  EXPECT_EQ(detail::external_interfaces.size(), 1u);

  register_external_interface(&iface2);
  EXPECT_EQ(detail::external_interfaces.size(), 2u);

  // Exceeding NETWORK_EXTERNAL_INTERFACE_COUNT (2) is safely ignored.
  register_external_interface(&iface3);
  EXPECT_EQ(detail::external_interfaces.size(), 2u);
}

TEST_F(ExternalNetworkInterfaceTest, IsConnectedReflectsInterfaceState) {
  // With no external interface registered, host builds assume connected.
  EXPECT_TRUE(is_connected());

  MockExternalNetworkInterface iface;
  register_external_interface(&iface);

  EXPECT_FALSE(is_connected());
  iface.connected = true;
  EXPECT_TRUE(is_connected());
  iface.connected = false;
  EXPECT_FALSE(is_connected());
}

TEST_F(ExternalNetworkInterfaceTest, IsDisabledTruthTableAcrossMultipleInterfaces) {
  MockExternalNetworkInterface iface1;
  MockExternalNetworkInterface iface2;
  register_external_interface(&iface1);
  register_external_interface(&iface2);

  // Both enabled -> not disabled.
  iface1.disabled = false;
  iface2.disabled = false;
  EXPECT_FALSE(is_disabled());

  // One disabled, one active -> not disabled.
  iface1.disabled = true;
  iface2.disabled = false;
  EXPECT_FALSE(is_disabled());

  // Both disabled -> disabled.
  iface1.disabled = true;
  iface2.disabled = true;
  EXPECT_TRUE(is_disabled());
}

TEST_F(ExternalNetworkInterfaceTest, GetUseAddressExplicitVsFallback) {
  MockExternalNetworkInterface iface;
  register_external_interface(&iface);

  const std::string fallback = App.get_name() + ".local";
  char buf[USE_ADDRESS_BUFFER_SIZE];

  iface.use_address = nullptr;
  EXPECT_STREQ(get_use_address_to(buf), fallback.c_str());

  iface.use_address = "";
  EXPECT_STREQ(get_use_address_to(buf), fallback.c_str());

  iface.use_address = "ext-device.local";
  EXPECT_STREQ(get_use_address_to(buf), "ext-device.local");
}

TEST_F(ExternalNetworkInterfaceTest, GetIpAddressesReporting) {
  MockExternalNetworkInterface iface;
  iface.connected = true;
  iface.ips[0] = IPAddress("10.0.0.42");
  register_external_interface(&iface);

  IPAddresses reported = get_ip_addresses();
  EXPECT_EQ(reported[0], IPAddress("10.0.0.42"));
}

}  // namespace esphome::network::testing

#endif  // NETWORK_EXTERNAL_INTERFACE_COUNT
#endif  // USE_HOST
