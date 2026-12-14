#pragma once

namespace Alder
{
    /**
     * keep the constructor and destructor empty.
     * use startUp() and shutDown() to manage resources in the right order.
     *
     * if B needs A, start A before B and shut down B before A.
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