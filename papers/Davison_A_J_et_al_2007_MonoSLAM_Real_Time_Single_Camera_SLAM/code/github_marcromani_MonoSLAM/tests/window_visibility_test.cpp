#include "../common/capture_options.hpp"

int main() {
    bool visible = false;
    if (mono_cli::updateWindowVisibility(-1.0, visible) ||
        mono_cli::updateWindowVisibility(0.0, visible) ||
        mono_cli::updateWindowVisibility(0.0, visible) ||
        mono_cli::updateWindowVisibility(1.0, visible) ||
        mono_cli::updateWindowVisibility(-1.0, visible) ||
        !mono_cli::updateWindowVisibility(0.0, visible))
        return 1;
    return 0;
}
