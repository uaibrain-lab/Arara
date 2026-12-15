#include "../../../src/core/file_sys/arara_save_mount_epochs.h"
#include <cassert>

int main() {
    FileSys::AraraSaveObserver::MountEpochs epochs;
    assert(!epochs.Valid(0));
    auto a = epochs.Issue();
    auto b = epochs.Issue();
    assert(a != b && epochs.Valid(a) && epochs.Valid(b));
    assert(!epochs.Valid(b + 1));
    epochs.Reset();
    assert(!epochs.Valid(a) && !epochs.Valid(b));
    auto c = epochs.Issue();
    assert(c != a && c != b && epochs.Valid(c));
    assert(!epochs.Valid(a) && !epochs.Valid(b));
    epochs.Reset();
    assert(!epochs.Valid(c));
}
