#pragma once

#include "../helpers/Memory.hpp"
#include "../ui/Calculator.hpp"

namespace Hyprtoolkit {
    class IBackend;
}

class CApp {
  public:
    CApp(eMode mode);
    ~CApp();

    // returns the exit code
    int run();

  private:
    void                      quit(int exitCode);

    SP<Hyprtoolkit::IBackend> m_backend;
    UP<CCalculator>           m_calculator;

    eMode                     m_mode = MODE_BASIC;

    int                       m_exitCode = 0;
};
