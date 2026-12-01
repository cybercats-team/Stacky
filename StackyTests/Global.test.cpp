#include "pch.h"
#include "Stacky/Global.h"

#include <type_traits>

class Global_Fixtures : public ::testing::Test {
protected:
    template <class Impl, class Intf>
    using Global = Stacky::Global<Impl, Intf>;
};

namespace Global_Tests {
    using namespace Stacky;

    // Test implementations

    struct SameInstanceImpl {
        int value{ 42 };
    };

    struct MutableReferenceImpl {
        int value{ 42 };
    };

    struct DefaultBasicImpl {
        int value{ 42 };
    };

    struct ICounter {
        virtual ~ICounter() = default;

        virtual void Set(int value) = 0;
        virtual int GetValue() const = 0;
    };

    struct CounterImpl : ICounter {
        int value{ 0 };

        void Set(int newValue) override {
            value = newValue;
        }

        int GetValue() const override {
            return value;
        }
    };

    struct CounterReferenceImpl : ICounter {
        int value{ 0 };

        void Set(int newValue) override {
            value = newValue;
        }

        int GetValue() const override {
            return value;
        }
    };

    struct SpecializationImpl : ICounter {
        int value{ 0 };

        void Set(int newValue) override {
            value = newValue;
        }

        int GetValue() const override {
            return value;
        }
    };

    struct AggregateImpl {
        uint32_t value;
        bool flag;
    };

    struct NonCopyableImpl {
        NonCopyableImpl() = default;

        NonCopyableImpl(const NonCopyableImpl&) = delete;
        NonCopyableImpl& operator=(const NonCopyableImpl&) = delete;

        int GetValue() const {
            return 123;
        }
    };


    // Valid scenarios

    TEST_F(Global_Fixtures, ValidScenarios_GetReturnsSameInstance)
    {
        using SameInstanceGlobal = Global<SameInstanceImpl, SameInstanceImpl>;

        SameInstanceImpl& first = SameInstanceGlobal::Get();
        SameInstanceImpl& second = SameInstanceGlobal::Get();

        EXPECT_EQ(&first, &second);
    }

    TEST_F(Global_Fixtures, ValidScenarios_GetReturnsMutableReference)
    {
        using MutableGlobal = Global<MutableReferenceImpl, MutableReferenceImpl>;

        MutableReferenceImpl& first = MutableGlobal::Get();
        first.value = 100;

        MutableReferenceImpl& second = MutableGlobal::Get();

        EXPECT_EQ(second.value, 100);
    }

    TEST_F(Global_Fixtures, ValidScenarios_GetExposesImplementationThroughInterface)
    {
        using CounterGlobal = Global<CounterImpl, ICounter>;

        ICounter& counter = CounterGlobal::Get();

        counter.Set(42);

        EXPECT_EQ(counter.GetValue(), 42);
    }

    TEST_F(Global_Fixtures, ValidScenarios_GetReturnsInterfaceReference)
    {
        using CounterGlobal = Global<CounterReferenceImpl, ICounter>;

        static_assert(
            std::is_same<
                decltype(CounterGlobal::Get()),
                ICounter&
            >::value,
            "Get() must return a reference to the configured interface type"
        );

        ICounter& counter = CounterGlobal::Get();

        EXPECT_EQ(counter.GetValue(), 0);
    }

    TEST_F(Global_Fixtures, ValidScenarios_DefaultInterfaceTypeIsImplementation)
    {
        using BasicGlobal = Stacky::Global<DefaultBasicImpl>;

        static_assert(
            std::is_same<
                decltype(BasicGlobal::Get()),
                DefaultBasicImpl&
            >::value,
            "IntfType must default to ImplType"
        );

        EXPECT_EQ(BasicGlobal::Get().value, 42);
    }


    // Error handling

    TEST_F(Global_Fixtures, ErrorHandling_GlobalCannotBeDefaultConstructed)
    {
        using BasicGlobal = Global<DefaultBasicImpl, DefaultBasicImpl>;

        EXPECT_FALSE(
            std::is_default_constructible<BasicGlobal>::value
        );
    }


    // Edge cases

    TEST_F(Global_Fixtures, EdgeCases_DifferentSpecializationsOwnDifferentInstances)
    {
        using ConcreteGlobal = Global<SpecializationImpl, SpecializationImpl>;
        using InterfaceGlobal = Global<SpecializationImpl, ICounter>;

        SpecializationImpl& concrete = ConcreteGlobal::Get();
        ICounter& interface = InterfaceGlobal::Get();

        // Different template specializations own independent instances.
        EXPECT_NE(
            static_cast<ICounter*>(&concrete),
            &interface
        );

        concrete.value = 10;
        interface.Set(20);

        EXPECT_EQ(concrete.GetValue(), 10);
        EXPECT_EQ(interface.GetValue(), 20);
    }

    TEST_F(Global_Fixtures, EdgeCases_ImplementationIsValueInitialized)
    {
        using AggregateGlobal = Global<AggregateImpl, AggregateImpl>;

        AggregateImpl& instance = AggregateGlobal::Get();

        // The static instance is value-initialized using {}.
        EXPECT_EQ(instance.value, 0U);
        EXPECT_FALSE(instance.flag);
    }

    TEST_F(Global_Fixtures, EdgeCases_NonCopyableImplementationCanBeAccessed)
    {
        using NonCopyableGlobal = Global<NonCopyableImpl, NonCopyableImpl>;

        NonCopyableImpl& first = NonCopyableGlobal::Get();
        NonCopyableImpl& second = NonCopyableGlobal::Get();

        EXPECT_EQ(&first, &second);
        EXPECT_EQ(first.GetValue(), 123);
    }

}