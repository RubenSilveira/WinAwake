#ifndef REGISTRY_H
#define REGISTRY_H

#include <stdbool.h>

bool RegistryGetActiveOnStart(void);
void RegistrySetActiveOnStart(bool enabled);

#endif // REGISTRY_H
