#pragma once

#include <sstream>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <algorithm>
#include <functional>
#include <iostream>
#include <set>
#include <memory>

#include "Core/Log/Log.h"
#include "Core/Core.h"
#include  "Base.h"
#include "Core/Debug/Assert.h"
#include "Core/Time/TeaTime.h"

#ifdef TC_PLATFORM_WINDOWS
#include <windows.h>
#endif