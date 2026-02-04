/**
 * @file test_lowstate_footforce.cpp
 * @brief Test subscriber for LowState foot_force field
 * 
 * This program subscribes to rt/lowstate and prints the foot_force values
 * to verify that foot contact forces are correctly transmitted via the
 * standard LowState message.
 * 
 * foot_force order: [0]=FR, [1]=FL, [2]=RR, [3]=RL
 * 
 * Compile:
 *   g++ -std=c++17 -O2 -o test_lowstate_footforce test_lowstate_footforce.cpp \
 *       -I/usr/local/include -L/usr/local/lib \
 *       -lunitree_sdk2 -lddsc -lddsrt
 * 
 * Run:
 *   export LD_LIBRARY_PATH=/usr/local/lib:$LD_LIBRARY_PATH
 *   ./test_lowstate_footforce
 */

#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <unitree/robot/channel/channel_subscriber.hpp>
#include <unitree/idl/go2/LowState_.hpp>

class LowStateFootForceHandler
{
public:
    void handler(const void* msg)
    {
        const auto& lowstate = *(const unitree_go::msg::dds_::LowState_*)msg;
        
        static int count = 0;
        if (count++ % 50 == 0) {  // Print every 50 messages (~1Hz at 50Hz rate)
            const auto& foot_force = lowstate.foot_force();
            
            std::cout << std::fixed << std::setprecision(1);
            std::cout << "LowState foot_force: "
                      << "FR=" << foot_force[0] << "N, "
                      << "FL=" << foot_force[1] << "N, "
                      << "RR=" << foot_force[2] << "N, "
                      << "RL=" << foot_force[3] << "N | "
                      << "Total=" << (foot_force[0] + foot_force[1] + foot_force[2] + foot_force[3]) << "N"
                      << std::endl;
        }
    }
};

int main(int argc, char* argv[])
{
    int domain_id = 0;
    std::string interface = "lo";
    
    if (argc > 1) domain_id = std::atoi(argv[1]);
    if (argc > 2) interface = argv[2];
    
    std::cout << "Testing LowState foot_force subscription" << std::endl;
    std::cout << "Domain ID: " << domain_id << ", Interface: " << interface << std::endl;
    std::cout << "foot_force order: [0]=FR, [1]=FL, [2]=RR, [3]=RL" << std::endl;
    std::cout << "-------------------------------------------" << std::endl;
    
    // Initialize channel factory
    unitree::robot::ChannelFactory::Instance()->Init(domain_id, interface);
    
    // Create subscriber
    LowStateFootForceHandler handler;
    unitree::robot::ChannelSubscriber<unitree_go::msg::dds_::LowState_> subscriber("rt/lowstate");
    subscriber.InitChannel(std::bind(&LowStateFootForceHandler::handler, &handler, std::placeholders::_1));
    
    std::cout << "Subscribed to rt/lowstate, waiting for data..." << std::endl;
    
    // Keep running
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    return 0;
}
