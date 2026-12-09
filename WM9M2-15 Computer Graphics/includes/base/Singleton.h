#pragma once

namespace Alder
{
    /**
     * Note:
     * Derived classed make sure that their constructors and destructors are empty,
     * and implement startUp() and shutDown() methods to manage their dependency relationships.
     *
     * For example:
     * if class B relies on class A, then class A should be started up before class B
     * and shut down after class B.
     */
    class Singleton
    {
    public:
        /// Override to initialize the service.
        virtual void startUp() = 0;

        /// Override to release service resources.
        virtual void shutDown() = 0;

    protected:
        Singleton() = default;
        ~Singleton() = default;

    private:
        Singleton(const Singleton &) = delete;
        Singleton &operator=(const Singleton &) = delete;
    };
}