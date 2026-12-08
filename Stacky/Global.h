#ifndef GLOBAL_H
#define GLOBAL_H

class Global_Fixtures;

/**
 * @file Global.h
 * @brief Provides globally accessible, statically allocated instances.
 *
 * Stacky - A lightweight container library for embedded projects
 * Copyright (C) 2026 cybercats-team <alexcyberneticist@gmail.com>.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

namespace Stacky {
    /**
     * @brief Provides access to a globally shared, statically allocated instance.
     *
     * Global creates and owns a single static instance of the specified
     * implementation type and provides access to it through a static Get()
     * method.
     *
     * The implementation can optionally be exposed through an interface type,
     * allowing consumers to depend on an abstraction rather than the concrete
     * implementation.
     *
     * The class is non-instantiable. Access to the implementation instance
     * is provided exclusively through its static interface.
     *
     * @tparam ImplType Concrete implementation type of the global instance.
     *                   Must be default constructible.
     *
     * @tparam IntfType Interface type exposed to consumers.
     *                   Defaults to ImplType. When different from ImplType,
     *                   ImplType must be implicitly convertible to IntfType&.
     *
     * @note A separate instance is maintained for each unique
     *       Global<ImplType, IntfType> template specialization.
     *
     * @note The implementation instance has static storage duration and
     *       is initialized during program startup.
     *
     * @warning The initialization order of dynamically initialized instances
     *          across different translation units is not guaranteed.
     *
     * @warning Access to the underlying implementation is not inherently
     *          thread-safe. Synchronization of concurrent operations is
     *          the responsibility of the implementation or its callers.
     *
     * @warning The implementation instance is destroyed during program
     *          termination. Avoid accessing it from static destructors
     *          whose destruction order is not guaranteed.
     */
    template <class ImplType, class IntfType = ImplType>
    class Global {
        friend class ::Global_Fixtures;
    public:

        /**
         * @brief Prevents construction of Global objects.
         *
         * Global is intended to be used exclusively through static methods.
         */
        Global() = delete;

        /**
         * @brief Returns a reference to the global implementation instance.
         *
         * Returns the statically allocated implementation instance through
         * the configured interface type.
         *
         * The returned reference refers to the same object for every call
         * to Get() on the same Global template specialization.
         *
         * @return Mutable reference to the global instance exposed as IntfType.
         */
        static IntfType& Get() {
            return s_instance;
        }

    private:

        /**
         * @brief Statically allocated implementation instance.
         *
         * One instance is maintained for each unique
         * Global<ImplType, IntfType> template specialization.
         */
        static ImplType s_instance;
    };

    /**
     * @brief Defines the statically allocated implementation instance.
     *
     * Value-initializes the implementation object.
     *
     * @tparam ImplType Concrete implementation type.
     * @tparam IntfType Interface type exposed by Global.
     */
    template <class ImplType, class IntfType>
    ImplType Global<ImplType, IntfType>::s_instance{};

}

#endif