#pragma once
#include "core/PrecompiledHeader.hpp"



class Event;

class Subscription {
    public:

        void* instance;
        void (*rawCallback_)(void*, const Event&, void*);
        void* memberFunctionPtr;
        std::type_index typeIndex;

        template<class T>
        Subscription(void* instance, 
                    void (*rawCallback)(void*, const Event&, void*),
                    void* memberFunctionPtr)
            : instance(instance),
            rawCallback_(rawCallback),
            typeIndex(std::type_index(typeid(T))),
            memberFunctionPtr(memberFunctionPtr) {}


        void invoke(const Event& event) const;

        bool operator==(const Subscription& other) const {
            return instance == other.instance && 
                memberFunctionPtr == other.memberFunctionPtr &&
                typeIndex == other.typeIndex;
        }


        void* getInstance() const { return instance; }
        void* getMemberFunctionPtr() const { return memberFunctionPtr; }
        std::type_index getTypeIndex() const { return typeIndex; }
};
