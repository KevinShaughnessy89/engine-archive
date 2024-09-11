#pragma once

#include "core/PrecompiledHeader.hpp"

class Subscription {
    public:
        template<class T>
        Subscription(void* instance, 
                    void (*rawCallback)(void*, const Event&, void*),
                    void* memberFunctionPtr)
            : instance_(instance),
            rawCallback_(rawCallback),
            typeIndex_(std::type_index(typeid(T))),
            memberFunctionPtr_(memberFunctionPtr) {}


        void invoke(const Event& event) const {
            rawCallback_(instance_, event, memberFunctionPtr_);
        }

        bool operator==(const Subscription& other) const {
            return instance_ == other.instance_ && 
                memberFunctionPtr_ == other.memberFunctionPtr_ &&
                typeIndex_ == other.typeIndex_;
        }


        void* getInstance() const { return instance_; }
        void* getMemberFunctionPtr() const { return memberFunctionPtr_; }
        std::type_index getTypeIndex() const { return typeIndex_; }

        void* instance_;
        void (*rawCallback_)(void*, const Event&, void);
        void* memberFunctionPtr_;
        std::type_index typeIndex_;

    private:
        void* instance_;
        void (*rawCallback_)(void*, const Event&, void*);
        void* memberFunctionPtr_;
        std::type_index typeIndex_;};