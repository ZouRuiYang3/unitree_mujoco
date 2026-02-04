#ifndef CONTACT_FORCE_PUBLISHER_HPP
#define CONTACT_FORCE_PUBLISHER_HPP

#include "simulate.h"
#include <mujoco/mujoco.h>
#include <unitree/common/thread/recurrent_thread.hpp>
#include "msg/FootForce_.hpp"
#include "unitree/robot/channel/channel_publisher.hpp"
#include <array>
#include <string>
#include <cstring>
#include <mutex>

namespace mj = ::mujoco;
using namespace unitree::robot;

#define TOPIC_FOOTFORCE "rt/footforce"

// Go2 foot geom names (the actual contact geometry)
const std::array<std::string, 4> FOOT_GEOM_NAMES = {"FL", "FR", "RL", "RR"};
const float CONTACT_FORCE_THRESHOLD = 2.0f;  // N, same as Python code

class ContactForcePublisher
{
public:
    ContactForcePublisher(mj::Simulate* sim, float update_dt_s,
                          int domain_id, const std::string& interface)
        : mj_sim_(sim)
    {
        update_dt_us_ = static_cast<int>(update_dt_s * 1e6);
        
        // Initialize DDS
        ChannelFactory::Instance()->Init(domain_id, interface);
        initFootForcePublisher();
        
        printf("ContactForcePublisher: initialized on topic %s\n", TOPIC_FOOTFORCE);
        printf("  Update rate: %.1f Hz\n", 1.0f / update_dt_s);
        printf("  Contact threshold: %.1f N\n", CONTACT_FORCE_THRESHOLD);
        
        // Start publishing thread
        thread_ = std::make_shared<unitree::common::RecurrentThread>(
            "ContactForcePublisher",
            UT_CPU_ID_NONE, update_dt_us_,
            std::bind(&ContactForcePublisher::updateAndPublish, this));
    }
    
    ~ContactForcePublisher() = default;

private:
    void initFootForcePublisher()
    {
        // Initialize message with zeros (vector is already pre-sized by constructor)
        for(int i = 0; i < 12; ++i)
            foot_force_msg_.foot_forces()[i] = 0.0f;
        for(int i = 0; i < 4; ++i)
        {
            foot_force_msg_.contact_states()[i] = 0.0f;
        }
        
        // Create publisher
        foot_force_publisher_.reset(
            new ChannelPublisher<unitree_go::msg::dds_::FootForce_>(TOPIC_FOOTFORCE));
        foot_force_publisher_->InitChannel();
    }
    
    void updateAndPublish()
    {
        if(mj_sim_->m_ == nullptr || mj_sim_->d_ == nullptr)
            return;
        
        // Lock simulation data to prevent race conditions
        std::unique_lock<std::recursive_mutex> lock(mj_sim_->mtx);
        
        const mjModel* m = mj_sim_->m_;
        const mjData* d = mj_sim_->d_;
        
        if(m == nullptr || d == nullptr)
            return;
        
        // Get foot geom IDs (these are the actual contact geometries)
        std::array<int, 4> foot_geom_ids;
        for(int i = 0; i < 4; ++i)
        {
            foot_geom_ids[i] = mj_name2id(m, mjOBJ_GEOM, FOOT_GEOM_NAMES[i].c_str());
        }
        
        // Reset forces to zero
        std::array<float, 12> forces = {0.0f};
        
        // Iterate through all contacts
        int ncon = d->ncon;
        for(int i = 0; i < ncon; ++i)
        {
            const mjContact& contact = d->contact[i];
            
            // Check which foot geom this contact involves
            for(int f = 0; f < 4; ++f)
            {
                if(contact.geom1 == foot_geom_ids[f] || contact.geom2 == foot_geom_ids[f])
                {
                    // Get contact force (6D: force + torque)
                    mjtNum contact_force[6];
                    mj_contactForce(m, d, i, contact_force);
                    
                    // Store force components (first 3 elements)
                    // Accumulate forces (in case of multiple contact points per foot)
                    forces[f * 3 + 0] += static_cast<float>(contact_force[0]);
                    forces[f * 3 + 1] += static_cast<float>(contact_force[1]);
                    forces[f * 3 + 2] += static_cast<float>(contact_force[2]);
                    
                    break;
                }
            }
        }
        
        // Update message
        for(int i = 0; i < 12; ++i)
        {
            foot_force_msg_.foot_forces()[i] = forces[i];
        }
        
        // Compute contact states based on force magnitude
        for(int f = 0; f < 4; ++f)
        {
            float fx = forces[f * 3 + 0];
            float fy = forces[f * 3 + 1];
            float fz = forces[f * 3 + 2];
            float force_magnitude = std::sqrt(fx*fx + fy*fy + fz*fz);
            
            foot_force_msg_.contact_states()[f] = 
                (force_magnitude > CONTACT_FORCE_THRESHOLD) ? 1.0f : 0.0f;
        }
        
        // Publish
        if(foot_force_publisher_ != nullptr)
        {
            foot_force_publisher_->Write(foot_force_msg_);
        }
    }

private:
    mj::Simulate* mj_sim_;
    int update_dt_us_;
    unitree::common::RecurrentThreadPtr thread_;
    ChannelPublisherPtr<unitree_go::msg::dds_::FootForce_> foot_force_publisher_;
    unitree_go::msg::dds_::FootForce_ foot_force_msg_;
};

#endif // CONTACT_FORCE_PUBLISHER_HPP
