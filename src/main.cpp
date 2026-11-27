// Minimal entry point wiring up the core App.
#include "core/App/App.h"
#include "utils/io/AppPaths.h"

int main() {
    try {
        swish::util::paths::configure_process_environment();
        swish::App app;
        return app.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "swish fatal: %s\n", e.what());
        return 1;
    }
}
