#include "App.hpp"

#include "../helpers/Logger.hpp"
#include "../ui/Calculator.hpp"

#include <hyprtoolkit/core/Backend.hpp>

using namespace Hyprtoolkit;

CApp::CApp() = default;

CApp::~CApp() = default;

int CApp::run() {
    auto data           = IBackend::SBackendCreationData();
    data.pLogConnection = makeShared<Hyprutils::CLI::CLoggerConnection>(*g_logger);
    data.pLogConnection->setName("hyprtoolkit");

    m_backend = IBackend::createWithData(data);
    if (!m_backend) {
        g_logger->log(LOG_CRIT, "Couldn't create a backend");
        return 1;
    }

    m_calculator = makeUnique<CCalculator>(m_backend);
    m_calculator->m_events.closed.listenStatic([this] { quit(0); });

    if (!m_calculator->open()) {
        g_logger->log(LOG_CRIT, "Couldn't open a window");
        return 1;
    }

    m_backend->enterLoop();

    return m_exitCode;
}

void CApp::quit(int exitCode) {
    m_exitCode = exitCode;

    // not from a handler, whatever is calling us might get destroyed
    m_backend->addIdle([this] {
        m_calculator.reset();
        m_backend->destroy();
    });
}
