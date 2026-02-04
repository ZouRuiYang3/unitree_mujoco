/**
 * @file footforce_subscriber.cpp
 * @brief Subscribe to foot contact force data from MuJoCo simulation via DDS
 * 
 * This subscriber receives foot contact forces published by the simulator.
 * It can be used to verify the contact force data matches the training pipeline.
 * 
 * Compile:
 *   mkdir -p build && cd build
 *   cmake .. && make footforce_subscriber
 * 
 * Run:
 *   ./build/footforce_subscriber [domain_id] [interface]
 *   Example: ./build/footforce_subscriber 0 lo
 */

#include <iostream>
#include <iomanip>
#include <cmath>
#include <thread>
#include <chrono>
#include <unitree/robot/channel/channel_subscriber.hpp>

// Include the FootForce message definition
// Note: This is a copy from simulate/src/msg/FootForce_.hpp
// In production, you should properly share the message definition

namespace unitree_go
{
namespace msg
{
namespace dds_
{
class FootForce_
{
private:
 std::vector<float> foot_forces_;
 std::vector<float> contact_states_;

public:
  FootForce_() {
    foot_forces_.resize(12, 0.0f);
    contact_states_.resize(4, 0.0f);
  }

  explicit FootForce_(
    const std::vector<float>& foot_forces,
    const std::vector<float>& contact_states) :
    foot_forces_(foot_forces),
    contact_states_(contact_states) { }

  const std::vector<float>& foot_forces() const { return this->foot_forces_; }
  std::vector<float>& foot_forces() { return this->foot_forces_; }
  void foot_forces(const std::vector<float>& _val_) { this->foot_forces_ = _val_; }
  void foot_forces(std::vector<float>&& _val_) { this->foot_forces_ = _val_; }
  
  const std::vector<float>& contact_states() const { return this->contact_states_; }
  std::vector<float>& contact_states() { return this->contact_states_; }
  void contact_states(const std::vector<float>& _val_) { this->contact_states_ = _val_; }
  void contact_states(std::vector<float>&& _val_) { this->contact_states_ = _val_; }

  bool operator==(const FootForce_& _other) const
  {
    return foot_forces_ == _other.foot_forces_ &&
      contact_states_ == _other.contact_states_;
  }

  bool operator!=(const FootForce_& _other) const
  {
    return !(*this == _other);
  }
};
}
}
}

#include "dds/topic/TopicTraits.hpp"
#include "org/eclipse/cyclonedds/topic/datatopic.hpp"

namespace org {
namespace eclipse {
namespace cyclonedds {
namespace topic {

template <> constexpr const char* TopicTraits<::unitree_go::msg::dds_::FootForce_>::getTypeName()
{
  return "unitree_go::msg::dds_::FootForce_";
}

template <> constexpr bool TopicTraits<::unitree_go::msg::dds_::FootForce_>::isSelfContained()
{
  return false;
}

template <> constexpr bool TopicTraits<::unitree_go::msg::dds_::FootForce_>::isKeyless()
{
  return true;
}

} //namespace topic
} //namespace cyclonedds
} //namespace eclipse
} //namespace org

namespace dds {
namespace topic {
template <>
struct topic_type_name<::unitree_go::msg::dds_::FootForce_>
{
    static std::string value()
    {
      return org::eclipse::cyclonedds::topic::TopicTraits<::unitree_go::msg::dds_::FootForce_>::getTypeName();
    }
};
}
}

REGISTER_TOPIC_TYPE(::unitree_go::msg::dds_::FootForce_)

namespace org{
namespace eclipse{
namespace cyclonedds{
namespace core{
namespace cdr{

template<>
propvec &get_type_props<::unitree_go::msg::dds_::FootForce_>() {
  static thread_local std::mutex mtx;
  static thread_local propvec props;
  static thread_local entity_properties_t *props_end = nullptr;
  static thread_local std::atomic_bool initialized {false};
  key_endpoint keylist;
  if (initialized.load(std::memory_order_relaxed)) {
    auto ptr = props.data();
    while (ptr < props_end)
      (ptr++)->is_present = false;
    return props;
  }
  std::lock_guard<std::mutex> lock(mtx);
  if (initialized.load(std::memory_order_relaxed)) {
    auto ptr = props.data();
    while (ptr < props_end)
      (ptr++)->is_present = false;
    return props;
  }
  props.clear();
  props.push_back(entity_properties_t(0, 0, false, bb_unset, extensibility::ext_final));
  props.push_back(entity_properties_t(1, 0, false, bb_unset, extensibility::ext_final, false));
  props.push_back(entity_properties_t(1, 1, false, bb_unset, extensibility::ext_final, false));
  entity_properties_t::finish(props, keylist);
  props_end = props.data() + props.size();
  initialized.store(true, std::memory_order_release);
  return props;
}

template<typename T, std::enable_if_t<std::is_base_of<cdr_stream, T>::value, bool> = true >
bool write(T& streamer, const ::unitree_go::msg::dds_::FootForce_& instance, entity_properties_t *props) {
  (void)instance;
  if (!streamer.start_struct(*props))
    return false;
  auto prop = streamer.first_entity(props);
  while (prop) {
    switch (prop->m_id) {
      case 0:
      if (!streamer.start_member(*prop))
        return false;
      if (!streamer.start_consecutive(false, true))
        return false;
      {
      uint32_t se_1 = uint32_t(instance.foot_forces().size());
      if (!write(streamer, se_1))
        return false;
      if (se_1 > 0 && !write(streamer, instance.foot_forces()[0], se_1))
        return false;
      }
      if (!streamer.finish_consecutive())
        return false;
      if (!streamer.finish_member(*prop))
        return false;
      break;
      case 1:
      if (!streamer.start_member(*prop))
        return false;
      if (!streamer.start_consecutive(false, true))
        return false;
      {
      uint32_t se_1 = uint32_t(instance.contact_states().size());
      if (!write(streamer, se_1))
        return false;
      if (se_1 > 0 && !write(streamer, instance.contact_states()[0], se_1))
        return false;
      }
      if (!streamer.finish_consecutive())
        return false;
      if (!streamer.finish_member(*prop))
        return false;
      break;
    }
    prop = streamer.next_entity(prop);
  }
  return streamer.finish_struct(*props);
}

template<typename S, std::enable_if_t<std::is_base_of<cdr_stream, S>::value, bool> = true >
bool write(S& str, const ::unitree_go::msg::dds_::FootForce_& instance, bool as_key) {
  auto &props = get_type_props<::unitree_go::msg::dds_::FootForce_>();
  str.set_mode(cdr_stream::stream_mode::write, as_key);
  return write(str, instance, props.data()); 
}

template<typename T, std::enable_if_t<std::is_base_of<cdr_stream, T>::value, bool> = true >
bool read(T& streamer, ::unitree_go::msg::dds_::FootForce_& instance, entity_properties_t *props) {
  (void)instance;
  if (!streamer.start_struct(*props))
    return false;
  auto prop = streamer.first_entity(props);
  while (prop) {
    switch (prop->m_id) {
      case 0:
      if (!streamer.start_member(*prop))
        return false;
      if (!streamer.start_consecutive(false, true))
        return false;
      {
      uint32_t se_1 = 0;
      if (!read(streamer, se_1))
        return false;
      instance.foot_forces().resize(se_1);
      if (se_1 > 0 && !read(streamer, instance.foot_forces()[0], se_1))
        return false;
      }
      if (!streamer.finish_consecutive())
        return false;
      if (!streamer.finish_member(*prop))
        return false;
      break;
      case 1:
      if (!streamer.start_member(*prop))
        return false;
      if (!streamer.start_consecutive(false, true))
        return false;
      {
      uint32_t se_1 = 0;
      if (!read(streamer, se_1))
        return false;
      instance.contact_states().resize(se_1);
      if (se_1 > 0 && !read(streamer, instance.contact_states()[0], se_1))
        return false;
      }
      if (!streamer.finish_consecutive())
        return false;
      if (!streamer.finish_member(*prop))
        return false;
      break;
    }
    prop = streamer.next_entity(prop);
  }
  return streamer.finish_struct(*props);
}

template<typename S, std::enable_if_t<std::is_base_of<cdr_stream, S>::value, bool> = true >
bool read(S& str, ::unitree_go::msg::dds_::FootForce_& instance, bool as_key) {
  auto &props = get_type_props<::unitree_go::msg::dds_::FootForce_>();
  str.set_mode(cdr_stream::stream_mode::read, as_key);
  return read(str, instance, props.data()); 
}

template<typename T, std::enable_if_t<std::is_base_of<cdr_stream, T>::value, bool> = true >
bool move(T& streamer, const ::unitree_go::msg::dds_::FootForce_& instance, entity_properties_t *props) {
  (void)instance;
  if (!streamer.start_struct(*props))
    return false;
  auto prop = streamer.first_entity(props);
  while (prop) {
    switch (prop->m_id) {
      case 0:
      case 1:
      if (!streamer.start_member(*prop))
        return false;
      if (!streamer.start_consecutive(false, true))
        return false;
      {
      uint32_t se_1 = 0;
      if (!move(streamer, se_1))
        return false;
      if (se_1 > 0 && !move(streamer, float(), se_1))
        return false;
      }
      if (!streamer.finish_consecutive())
        return false;
      if (!streamer.finish_member(*prop))
        return false;
      break;
    }
    prop = streamer.next_entity(prop);
  }
  return streamer.finish_struct(*props);
}

template<typename S, std::enable_if_t<std::is_base_of<cdr_stream, S>::value, bool> = true >
bool move(S& str, const ::unitree_go::msg::dds_::FootForce_& instance, bool as_key) {
  auto &props = get_type_props<::unitree_go::msg::dds_::FootForce_>();
  str.set_mode(cdr_stream::stream_mode::move, as_key);
  return move(str, instance, props.data()); 
}

template<typename T, std::enable_if_t<std::is_base_of<cdr_stream, T>::value, bool> = true >
bool max(T& streamer, const ::unitree_go::msg::dds_::FootForce_& instance, entity_properties_t *props) {
  (void)instance;
  if (!streamer.start_struct(*props))
    return false;
  auto prop = streamer.first_entity(props);
  while (prop) {
    switch (prop->m_id) {
      case 0:
      case 1:
      if (!streamer.start_member(*prop))
        return false;
      if (!streamer.start_consecutive(false, true))
        return false;
      {
      uint32_t se_1 = 0;
      if (!max(streamer, se_1))
        return false;
      if (se_1 > 0 && !max(streamer, float(), se_1))
        return false;
      }
      if (!streamer.finish_consecutive())
        return false;
      streamer.position(SIZE_MAX);
      if (!streamer.finish_member(*prop))
        return false;
      break;
    }
    prop = streamer.next_entity(prop);
  }
  return streamer.finish_struct(*props);
}

template<typename S, std::enable_if_t<std::is_base_of<cdr_stream, S>::value, bool> = true >
bool max(S& str, const ::unitree_go::msg::dds_::FootForce_& instance, bool as_key) {
  auto &props = get_type_props<::unitree_go::msg::dds_::FootForce_>();
  str.set_mode(cdr_stream::stream_mode::max, as_key);
  return max(str, instance, props.data()); 
}

} //namespace cdr
} //namespace core
} //namespace cyclonedds
} //namespace eclipse
} //namespace org


using namespace unitree::robot;

// Foot names for display
const char* FOOT_NAMES[4] = {"FL", "FR", "RL", "RR"};

// Message counter
int g_message_count = 0;

// Subscriber handler
void FootForceHandler(const void* msg)
{
    const unitree_go::msg::dds_::FootForce_* foot_force = 
        static_cast<const unitree_go::msg::dds_::FootForce_*>(msg);
    
    g_message_count++;
    
    // Clear screen and move cursor to top
    std::cout << "\033[2J\033[H";
    
    std::cout << "=== Foot Contact Force Subscriber ===" << std::endl;
    std::cout << "Messages received: " << g_message_count << std::endl;
    std::cout << "Received " << foot_force->foot_forces().size() << " force values, "
              << foot_force->contact_states().size() << " contact states" << std::endl;
    std::cout << std::endl;
    
    // Display contact states
    std::cout << "Contact States:" << std::endl;
    std::cout << "  ";
    for(int i = 0; i < 4; ++i)
    {
        float contact = (i < foot_force->contact_states().size()) ? 
                        foot_force->contact_states()[i] : 0.0f;
        std::cout << FOOT_NAMES[i] << ": " << (contact > 0.5f ? "▓▓" : "░░") << "  ";
    }
    std::cout << std::endl << std::endl;
    
    // Display forces in a table
    std::cout << "Foot Forces (N):" << std::endl;
    std::cout << std::setw(8) << "Foot" << std::setw(12) << "Fx" 
              << std::setw(12) << "Fy" << std::setw(12) << "Fz"
              << std::setw(12) << "|F|" << std::endl;
    std::cout << std::string(56, '-') << std::endl;
    
    for(int i = 0; i < 4; ++i)
    {
        float fx = (i*3+0 < foot_force->foot_forces().size()) ? 
                   foot_force->foot_forces()[i*3+0] : 0.0f;
        float fy = (i*3+1 < foot_force->foot_forces().size()) ? 
                   foot_force->foot_forces()[i*3+1] : 0.0f;
        float fz = (i*3+2 < foot_force->foot_forces().size()) ? 
                   foot_force->foot_forces()[i*3+2] : 0.0f;
        float magnitude = std::sqrt(fx*fx + fy*fy + fz*fz);
        
        std::cout << std::setw(8) << FOOT_NAMES[i]
                  << std::fixed << std::setprecision(2)
                  << std::setw(12) << fx
                  << std::setw(12) << fy
                  << std::setw(12) << fz
                  << std::setw(12) << magnitude
                  << std::endl;
    }
    std::cout << std::endl;
    
    // Total force
    float total_force = 0.0f;
    for(int i = 0; i < 4; ++i)
    {
        float fx = (i*3+0 < foot_force->foot_forces().size()) ? 
                   foot_force->foot_forces()[i*3+0] : 0.0f;
        float fy = (i*3+1 < foot_force->foot_forces().size()) ? 
                   foot_force->foot_forces()[i*3+1] : 0.0f;
        float fz = (i*3+2 < foot_force->foot_forces().size()) ? 
                   foot_force->foot_forces()[i*3+2] : 0.0f;
        total_force += std::sqrt(fx*fx + fy*fy + fz*fz);
    }
    std::cout << "Total contact force: " << std::fixed << std::setprecision(2) 
              << total_force << " N" << std::endl;
    
    // Robot weight estimate (Go2 is about 15kg, so ~147N)
    int num_contacts = 0;
    for(int i = 0; i < 4; ++i)
    {
        if(i < foot_force->contact_states().size() && 
           foot_force->contact_states()[i] > 0.5f)
            num_contacts++;
    }
    std::cout << "Feet in contact: " << num_contacts << "/4" << std::endl;
    
    std::cout << std::endl;
    std::cout << "Press Ctrl+C to exit..." << std::endl;
}

int main(int argc, char** argv)
{
    int domain_id = 0;
    std::string interface = "lo";
    
    if(argc > 1)
        domain_id = std::atoi(argv[1]);
    if(argc > 2)
        interface = argv[2];
    
    std::cout << "FootForce Subscriber" << std::endl;
    std::cout << "  Domain ID: " << domain_id << std::endl;
    std::cout << "  Interface: " << interface << std::endl;
    std::cout << "  Topic: rt/footforce" << std::endl;
    std::cout << std::endl;
    
    // Initialize DDS
    ChannelFactory::Instance()->Init(domain_id, interface);
    
    // Create subscriber
    ChannelSubscriber<unitree_go::msg::dds_::FootForce_> subscriber("rt/footforce");
    subscriber.InitChannel(FootForceHandler);
    
    std::cout << "Waiting for foot force messages..." << std::endl;
    
    // Keep running
    while(true)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    return 0;
}
