# P2. Vulkan objects at startup

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. Snippets are copied
> from the files; line numbers were checked that day and will drift (search for the function name if a line is
> off). Back to [00 prereq](README.md).

**How to read this page:** read Part A and the word table first. Then do the code walk (Part B) with the files
open. Part C (rigor) and Part D can wait for a second pass.

**Goal:** know the handful of Vulkan objects that exist before the first frame, what each one is for, and in
which order Swish creates them.

## Read first

- [ ] Khronos tutorial, [Introduction](https://docs.vulkan.org/tutorial/latest/00_Introduction.html) and the "Overview" chapter (the list of steps to draw a triangle).
- [ ] vkguide.dev, [Vulkan initialization](https://vkguide.dev/) chapter 1 (instance, device, swapchain).
- [ ] Look up each object in the spec index when you meet it, for example [VkDevice](https://docs.vulkan.org/refpages/latest/refpages/source/VkDevice.html).

---

## Part A: In plain words (layman)

### The analogy: opening a restaurant

Before a restaurant serves its first plate, a lot happens. Nobody cooks yet. You get a licence, rent a kitchen,
set up counters, buy plates, print order pads and hang a bell. Vulkan startup is the same. Nothing is drawn yet.
Swish only gets the tools ready.

We keep this one restaurant all the way through Part A.

| Restaurant | Vulkan object | Swish class |
|---|---|---|
| Your business licence from the city | **Instance** (`VkInstance`) | `VulkanContext` |
| A health inspector you invite in, who shouts when you break a rule | **Debug messenger** + **validation layer** | `VulkanContext` |
| The serving hatch into the dining room | **Surface** (`VkSurfaceKHR`), tied to the window | `VulkanContext` |
| A building you could rent (there may be several on the street) | **Physical device** (`VkPhysicalDevice`), a real GPU | `Device` |
| The kinds of counter in that building (cook counter, pass-through counter) | **Queue families** | `Device` |
| Your signed lease: this kitchen is now yours | **Logical device** (`VkDevice`) | `Device` |
| The order rails where you hang tickets for the cooks | **Queues** (`VkQueue`) | `Device` |
| The storeroom manager who hands out shelf space | **VMA allocator** | `Device` |
| A notebook of recipes you already worked out | **Pipeline cache** | `Device` |
| A small stack of plates going round between kitchen and table | **Swapchain** and its **images** | `Swapchain` |
| When the waiter may carry a plate out | **Present mode** | `Swapchain` |
| A pad of order tickets, one ticket per meal being prepared | **Command pool** and **command buffers** | `CommandManager` |
| Buzzers and lights: "plate is free", "meal is ready", "this ticket is done" | **Semaphores** and **fences** | `SyncObjects` |

### What problem is this solving?

The GPU is a separate machine. It has its own memory and its own work list. Your C++ program cannot just "draw".
It must say, very exactly:

- which GPU it wants,
- which work lines (queues) it will use,
- where finished pictures go (the window),
- how many pictures may be "in the air" at once,
- and how the CPU and GPU will tell each other "done".

Old APIs like OpenGL guessed all of this for you. The driver kept hidden state and made choices behind your back.
That was easy, but slow and hard to predict. Vulkan is **explicit**: you make every choice yourself, up front.
The startup code in Swish is exactly that list of choices.

### What goes wrong without each piece

- **No instance:** you cannot even ask "what GPUs are there?". The licence comes first.
- **No surface:** you can draw, but there is no hatch to the dining room. Nothing reaches the window.
- **Wrong physical device:** you might pick a building with no hatch at all (a GPU that cannot show to this window).
- **No queue:** you have cooks but nowhere to hang tickets. No work ever reaches the GPU.
- **One plate only (no swapchain):** the waiter carries the plate out while the cook still pours sauce on it. The
  diner sees half a meal. On screen that is **tearing** or flicker.
- **No buzzers (sync objects):** the cook grabs a plate the diner is still eating from. On screen that is garbage,
  or a crash.

### The order matters

You cannot rent a building before you have a licence. You cannot hang tickets before you have a kitchen. Each step
needs the one before it.

```mermaid
sequenceDiagram
    participant R as Renderer::init
    participant C as VulkanContext
    participant D as Device
    participant S as Swapchain
    participant M as CommandManager
    participant Y as SyncObjects
    R->>C: init(window)
    C->>C: create instance
    C->>C: create debug messenger (Debug builds only)
    C->>C: create surface from the GLFW window
    R->>D: init(instance, surface)
    D->>D: pick GPU, find queue families
    D->>D: create logical device, get queues
    D->>D: create VMA allocator and pipeline cache
    R->>S: init(device, surface, width, height)
    S->>S: pick format, present mode, size
    S->>S: create swapchain, get images, make image views
    R->>M: init(device, graphics family, 2)
    M->>M: create pool, allocate 2 command buffers
    R->>Y: init(device, 2, image count)
    Y->>Y: create fences and semaphores
```

Closing the restaurant goes **backwards**. You collect the order pads before you hand back the kitchen keys. You
hand back the keys before you give up the licence. If you hand back the building first, the cooks are still inside
with nothing under their feet. In Vulkan that is a crash, or a validation error.

```mermaid
graph LR
    A["Open: licence"] --> B["rent kitchen"] --> C["plates"] --> D["order pads"] --> E["buzzers"]
    E2["Close: buzzers"] --> D2["order pads"] --> C2["plates"] --> B2["kitchen"] --> A2["licence"]
```

### Where the Mac fits in

Apple does not ship Vulkan. Macs speak **Metal**. Swish uses **MoltenVK**, a translator that turns Vulkan calls into
Metal calls. Think of a restaurant whose cooks only speak another language, with an interpreter at the pass. Most
orders go through fine. A few Vulkan features have no Metal word, so they are missing (for example ray tracing).
Swish has to tell Vulkan "I accept a translated kitchen". That is the *portability* flag you will see in the code.

---

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| Handle | A ticket number for something the driver owns | An opaque value (`VkDevice`, `VkImage`...) that names a driver object; you never look inside it |
| Instance | Your connection to Vulkan | `VkInstance`: per-application state for the loader, layers and instance extensions |
| Physical device | A real GPU in the machine | `VkPhysicalDevice`: an enumerated adapter; you only query it, you do not create it |
| Logical device | Your private session on that GPU | `VkDevice`: created from a physical device with chosen queues, features and extensions |
| Queue family | A kind of work line, with a set of skills | A group of queues with the same `VkQueueFlags` capabilities |
| Queue | One work line you submit to | `VkQueue`: where command buffers are submitted and images presented |
| Surface | The window, as Vulkan sees it | `VkSurfaceKHR`: a platform window wrapped by the WSI extension |
| Swapchain | A ring of pictures shown on screen in turn | `VkSwapchainKHR`: a set of presentable images owned by the presentation engine |
| Image view | A way of looking at a picture | `VkImageView`: describes format and subresource range of a `VkImage` for use in a pass |
| Present mode | The rule for when a finished picture is shown | `VkPresentModeKHR`: FIFO, MAILBOX, IMMEDIATE, FIFO_RELAXED... |
| vblank | The moment the screen starts a new refresh | The vertical blanking interval; FIFO presents on it |
| Command pool | Where order pads come from | `VkCommandPool`: memory arena for command buffers of one queue family |
| Command buffer | One order pad of GPU work | `VkCommandBuffer`: a recorded list of commands, submitted to a queue |
| Fence | A light the CPU can watch | `VkFence`: signalled by the GPU, waited on by the host |
| Semaphore | A buzzer between GPU jobs | `VkSemaphore` (binary): GPU-to-GPU ordering between submissions and presentation |
| Validation layer | The inspector | `VK_LAYER_KHRONOS_validation`: checks every call against the spec's valid-usage rules |
| VMA | The storeroom manager | Vulkan Memory Allocator (AMD/GPUOpen): sub-allocates few big `VkDeviceMemory` blocks |
| MoltenVK | The interpreter to Metal | A Vulkan portability implementation layered on Apple's Metal |

---

## Part B: Guided code walk

Start at `Renderer::init`, [Renderer.cpp:43](../../src/renderer/Renderer/Renderer.cpp). Read only the
"Core Vulkan setup" part, down to `m_syncObjects->init(...)`. Follow each call one level down:

| Call in `init`           | Go to                                                                         | Find                                                                                           |
| ------------------------ | ----------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------- |
| `m_context->init`        | [VulkanContext.cpp:49](../../src/renderer/VulkanContext/VulkanContext.cpp)    | `createInstance`, `setupDebugMessenger`, `createSurface`                                       |
| `m_device->init`         | [Device.cpp:22](../../src/renderer/Pipeline/Device/Device.cpp)                | where the physical device is picked, where the queues come from, where VMA's allocator is made |
| `m_swapchain->init`      | [Swapchain.cpp:15](../../src/renderer/Swapchain/Swapchain.cpp)                | `chooseSwapSurfaceFormat`, `chooseSwapPresentMode`, `chooseSwapExtent`                         |
| `m_commandManager->init` | [CommandManager.cpp:10](../../src/renderer/CommandManager/CommandManager.cpp) | a pool, and how many command buffers                                                           |
| `m_syncObjects->init`    | [SyncObjects.cpp:20](../../src/renderer/SyncObjects/SyncObjects.cpp)          | how many fences, how many of each semaphore                                                    |
|                          |                                                                               |                                                                                                |

Skip everything after that (post-processing, IBL, passes). That is P4 onward.

### B1. The table of contents: `Renderer::init`

[Renderer.cpp:43](../../src/renderer/Renderer/Renderer.cpp)

```cpp
void Renderer::init(Window& window) {
    m_window = &window;

    // ── Core Vulkan setup ─────────────────────────────────────────
    m_context->init(m_window->getHandle());
    m_device->init(m_context->getInstance(), m_context->getSurface());

    int width, height;
    m_window->getFramebufferSize(&width, &height);
    m_swapchain->init(*m_device, m_context->getSurface(), static_cast<uint32_t>(width), static_cast<uint32_t>(height));

    m_cameraUniforms->init(m_device->getDevice(), m_device->getPhysicalDevice(), m_device->getAllocator(),
                           MAX_FRAMES_IN_FLIGHT);
    m_materialDescriptors->init(m_device->getDevice());

    m_commandManager->init(m_device->getDevice(), m_device->getQueueFamilies().graphicsFamily.value(),
                           MAX_FRAMES_IN_FLIGHT);

    m_syncObjects->init(m_device->getDevice(), MAX_FRAMES_IN_FLIGHT, m_swapchain->getImageCount());
```

- Read the arguments, not just the calls. Each call takes things the call before it made. That *is* the
  dependency order.
- `m_device->init` needs the instance **and** the surface. It needs the surface to ask "can this GPU show
  pictures in this window?".
- `getFramebufferSize` gives **pixels**, not window points. On a Retina Mac those differ by 2x.
- `m_cameraUniforms` and `m_materialDescriptors` sit in the middle. They are not part of P2; skip them.
- The command manager gets the **graphics family index**. A pool belongs to one queue family.
- `MAX_FRAMES_IN_FLIGHT` is 2, set at [RendererConfig.h:13](../../src/renderer/RendererConfig.h):

```cpp
static constexpr u32 MAX_FRAMES_IN_FLIGHT = 2;
```

### B2. Instance, inspector, window hatch: `VulkanContext`

[VulkanContext.cpp:13](../../src/renderer/VulkanContext/VulkanContext.cpp)

```cpp
#ifdef NDEBUG
constexpr bool kEnableValidationLayers = false;
#else
constexpr bool kEnableValidationLayers = true;
#endif
```

- Validation is on only when `NDEBUG` is **not** defined. Release and RelWithDebInfo both define `NDEBUG`.
- So `make run` and `make debug` both run **without** validation. Only a plain `-DCMAKE_BUILD_TYPE=Debug` build
  turns it on. The [Makefile](../../Makefile) comment above `debug-build` says the same and gives the command.

[VulkanContext.cpp:49](../../src/renderer/VulkanContext/VulkanContext.cpp)

```cpp
void VulkanContext::init(GLFWwindow* window) {
    createInstance();
    setupDebugMessenger();
    createSurface(window);
}
```

- Three steps, in this order. The messenger and the surface both need the instance.

[VulkanContext.cpp:85](../../src/renderer/VulkanContext/VulkanContext.cpp)

```cpp
    // MoltenVK on macOS requires the portability enumeration extension
#ifdef SWISH_BACKEND_APPLE
    extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
    createInfo.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif
```

- This is the "I accept a translated kitchen" flag. Without it, the loader hides MoltenVK. Then
  `vkEnumeratePhysicalDevices` finds no GPU on a Mac.
- `SWISH_BACKEND_APPLE` comes from CMake when the backend is `APPLE_METAL` ([CMakeLists.txt](../../CMakeLists.txt),
  search for `SWISH_BACKEND_APPLE`).

[VulkanContext.cpp:108](../../src/renderer/VulkanContext/VulkanContext.cpp)

```cpp
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
    if (kEnableValidationLayers) {
        createInfo.enabledLayerCount   = 1;
        createInfo.ppEnabledLayerNames = &kValidationLayer;

        populateDebugMessengerCreateInfo(debugCreateInfo);
        createInfo.pNext = &debugCreateInfo;
    } else {
        createInfo.enabledLayerCount = 0;
        createInfo.pNext             = nullptr;
    }
```

- The layer is enabled by name (`VK_LAYER_KHRONOS_validation`).
- The messenger info is also chained into `pNext`. Why? The real messenger needs an instance. This temporary one
  catches errors **inside** `vkCreateInstance` and `vkDestroyInstance` themselves.

[VulkanContext.cpp:136](../../src/renderer/VulkanContext/VulkanContext.cpp)

```cpp
void VulkanContext::createSurface(GLFWwindow* window) {
    if (glfwCreateWindowSurface(m_instance, window, nullptr, &m_surface) != VK_SUCCESS) {
        throw std::runtime_error("failed to create window surface!");
    }
}
```

- GLFW knows the platform window (a Cocoa window on Mac, Wayland or X11 on Arch). It wraps it as a `VkSurfaceKHR`.
- That is why the surface needs the GLFW window: Vulkan itself knows nothing about windows.

### B3. Pick the GPU: `Device::init`

[Device.cpp:22](../../src/renderer/Pipeline/Device/Device.cpp)

```cpp
void Device::init(VkInstance instance, VkSurfaceKHR surface) {
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

    int bestScore = 0;
    for (const auto& device : devices) {
        const int score = rateDevice(device, surface);
        if (score > bestScore) {
            bestScore        = score;
            m_physicalDevice = device;
        }
    }
    if (m_physicalDevice == VK_NULL_HANDLE) {
        throw std::runtime_error("no suitable GPU found — check Vulkan drivers and extensions");
    }
```

- The **two-call pattern**: call once with `nullptr` to get the count, size the vector, call again to fill it.
  You will see it everywhere in Vulkan.
- Each GPU gets a score. Highest wins. A score of 0 means "unusable", because the test is `score > bestScore` and
  `bestScore` starts at 0.

[Device.cpp:270](../../src/renderer/Pipeline/Device/Device.cpp)

```cpp
    int score = 0;
    if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
        score = 1000;
    } else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
        score = 100;
    }

    // Prefer the vendor that matches the configured backend
#if defined(SWISH_BACKEND_LINUX)
    if (properties.vendorID == 0x1002 || properties.vendorID == 0x10DE) score += 500;  // AMD / NVIDIA
#elif defined(SWISH_BACKEND_APPLE)
    if (properties.vendorID == 0x106B) score += 500;  // Apple GPU
#endif
```

- Discrete beats integrated. A matching vendor adds 500.
- MoltenVK reports an Apple-silicon GPU as integrated (shared memory), so on a Mac it should score
  100 + 500 = 600. The log line at line 43 prints the score; check it.
- Above this excerpt (lines 262 and 265), a GPU with no swapchain extension, or with no graphics or present queue,
  returns 0 at once.

[Device.cpp:229](../../src/renderer/Pipeline/Device/Device.cpp)

```cpp
QueueFamilyIndices Device::findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) const {
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    QueueFamilyIndices indices;
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { indices.graphicsFamily = i; }
        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
        if (presentSupport) { indices.presentFamily = i; }
    }
    return indices;
}
```

- `queueFlags & VK_QUEUE_GRAPHICS_BIT` is a **bit test**. `queueFlags` is a set of skills packed into bits. The
  `&` keeps only the graphics bit. Non-zero means "this family can draw". Part C works this out.
- "Can present" is a separate question, asked per family **and per surface**. That is the second reason the
  surface must exist before the device.
- Detail worth noticing: the loop has no `break`. If several families qualify, the **last** one wins. Most
  tutorials keep the first. On a GPU with one all-purpose family it makes no difference.
- `graphicsFamily` and `presentFamily` are `std::optional`. Empty means "not found". `isComplete()` in
  [Device.h:18](../../src/renderer/Pipeline/Device/Device.h) checks both are filled.

### B4. Sign the lease: logical device and queues

[Device.cpp:49](../../src/renderer/Pipeline/Device/Device.cpp)

```cpp
    // Build one VkDeviceQueueCreateInfo per unique family index so that the
    // present and graphics queues are both created when they differ.
    std::set<uint32_t> uniqueFamilies = {
        m_queueFamilies.graphicsFamily.value(),
        m_queueFamilies.presentFamily.value(),
    };

    float                                queuePriority = 1.0f;
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    queueCreateInfos.reserve(uniqueFamilies.size());
    for (uint32_t family : uniqueFamilies) {
        VkDeviceQueueCreateInfo qci{};
        qci.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        qci.queueFamilyIndex = family;
        qci.queueCount       = 1;
        qci.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(qci);
    }
```

- Queues are not created alone. You ask for them **inside** `vkCreateDevice`, one request per family.
- The `std::set` removes duplicates. If graphics and present are the same family, you get one request, not two.
  The spec forbids two requests for the same family.

[Device.cpp:142](../../src/renderer/Pipeline/Device/Device.cpp)

```cpp
    vkGetDeviceQueue(m_device, m_queueFamilies.graphicsFamily.value(), 0, &m_graphicsQueue);
    vkGetDeviceQueue(m_device, m_queueFamilies.presentFamily.value(), 0, &m_presentQueue);

    // Create the single VMA allocator for the whole renderer. Must match the
    // instance's API version (VK_API_VERSION_1_3, see VulkanContext).
    VmaAllocatorCreateInfo allocatorInfo{};
    allocatorInfo.instance         = instance;
    allocatorInfo.physicalDevice   = m_physicalDevice;
    allocatorInfo.device           = m_device;
    allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_3;
    if (vmaCreateAllocator(&allocatorInfo, &m_allocator) != VK_SUCCESS) {
        throw std::runtime_error("failed to create VMA allocator!");
    }
```

- `vkGetDeviceQueue` **gets** a queue; it does not create one. The queue was made with the device. You never
  destroy a queue either; it dies with the device.
- If the two families are equal, both handles are the same queue.
- One VMA allocator for the whole renderer. It needs all three: instance, physical device, device.
- Two more device-level things in this file: the 1.3 feature query (lines 86-112: dynamic rendering and
  synchronization2) and, at line 122, enabling `VK_KHR_portability_subset` when the GPU offers it. That second one
  is MoltenVK again: a portability device must have it enabled.
- `createPipelineCache()` (line 158) seeds the cache from the last run's file, so pipelines compile faster.

### B5. The plates: `Swapchain::init`

[Swapchain.cpp:24](../../src/renderer/Swapchain/Swapchain.cpp)

```cpp
    uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
    if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount) {
        imageCount = swapChainSupport.capabilities.maxImageCount;
    }
```

- Ask for one more than the minimum. Clamp to the maximum. A maximum of 0 means "no maximum".
- This is a **request**. The driver may make more. That is why line 63 asks the swapchain how many images it really
  made (the two-call pattern again).

Surface format ([Swapchain.cpp:103](../../src/renderer/Swapchain/Swapchain.cpp), `chooseSwapSurfaceFormat`):
Swish takes `B8G8R8A8_SRGB` with the sRGB colour space if offered, then `B8G8R8A8_UNORM`, then a 16-bit wide-gamut
format. A format is a pair: how pixels are stored, and what the numbers mean. `_SRGB` means the hardware converts
the shader's linear colour to sRGB on write.

[Swapchain.cpp:123](../../src/renderer/Swapchain/Swapchain.cpp)

```cpp
VkPresentModeKHR Swapchain::chooseSwapPresentMode(
    const std::vector<VkPresentModeKHR>& /*availablePresentModes*/) const {
    // FIFO waits for vblank (vsync). Cap FPS to the display refresh rate instead of
    // uncapped MAILBOX (~hundreds of fps). Spec guarantees FIFO is always available.
    return VK_PRESENT_MODE_FIFO_KHR;
}
```

- Swish ignores the list and always picks FIFO. That is safe: the spec requires every implementation to support
  FIFO.
- Effect: the frame rate is capped at the display refresh rate (vsync). Part C has the numbers.

[Swapchain.cpp:130](../../src/renderer/Swapchain/Swapchain.cpp)

```cpp
VkExtent2D Swapchain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t width,
                                       uint32_t height) const {
    if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
        return capabilities.currentExtent;
    } else {
        VkExtent2D actualExtent = {width, height};
        actualExtent.width =
            std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        actualExtent.height =
            std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
        return actualExtent;
    }
}
```

- If the surface already has a fixed size, use it.
- The special value `UINT32_MAX` means "you choose". Then Swish takes the framebuffer size and clamps it into the
  allowed range.

Image views ([Swapchain.cpp:70](../../src/renderer/Swapchain/Swapchain.cpp)): the swapchain **owns** its
images, so Swish never creates or destroys them. Swish **does** create one `VkImageView` per image, because a pass
draws into a view, not a raw image. So Swish must destroy the views (line 88).

### B6. Order pads: `CommandManager::init`

[CommandManager.cpp:10](../../src/renderer/CommandManager/CommandManager.cpp)

```cpp
void CommandManager::init(VkDevice device, uint32_t graphicsQueueFamily, uint32_t bufferCount) {
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = graphicsQueueFamily;

    VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &m_pool));

    m_buffers.resize(bufferCount);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool        = m_pool;
    allocInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = bufferCount;

    VK_CHECK(vkAllocateCommandBuffers(device, &allocInfo, m_buffers.data()));
}
```

- One pool, for the graphics family. Buffers from it may only go to queues of that family.
- `RESET_COMMAND_BUFFER_BIT` lets Swish reset one buffer at a time. Without it, you can only reset the whole pool.
- `bufferCount` is `MAX_FRAMES_IN_FLIGHT` = 2. One pad per frame being prepared, not one per swapchain image.
- Buffers are **allocated**, not created. They are freed when the pool is destroyed (see the comment at line 34).

### B7. Buzzers and lights: `SyncObjects::init`

[SyncObjects.cpp:20](../../src/renderer/SyncObjects/SyncObjects.cpp)

```cpp
void SyncObjects::init(VkDevice device, uint32_t framesInFlight, uint32_t swapchainImageCount) {
    m_imageAvailable.resize(framesInFlight);
    m_inFlightFences.resize(framesInFlight);

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t i = 0; i < framesInFlight; i++) {
        m_imageAvailable[i] = createBinarySemaphore(device);
        VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &m_inFlightFences[i]));
    }

    m_renderFinished.resize(swapchainImageCount);
    for (uint32_t i = 0; i < swapchainImageCount; i++) { m_renderFinished[i] = createBinarySemaphore(device); }
}
```

- Fences and "image available" semaphores: one per **frame in flight** (2).
- "Render finished" semaphores: one per **swapchain image**. P3 explains why (the short version is in
  [src/renderer/README.md](../../src/renderer/README.md), search `VUID-00067`).
- Fences start **signalled**. The frame loop waits on the fence before frame 0. An unsignalled fence there would
  wait forever.

### B8. Closing time: `Renderer::cleanup`

[Renderer.cpp:154](../../src/renderer/Renderer/Renderer.cpp)

```cpp
    // ── Core Vulkan teardown (R8): everything that uses the device first, then the device, then the instance ──
    m_syncObjects->cleanup(m_device->getDevice());
    m_commandManager->cleanup(m_device->getDevice());
    m_swapchain->cleanup(m_device->getDevice());
    m_device->cleanup();
    m_device.reset();
    if (m_context && m_context->getInstance()) m_context->cleanup();
    m_context.reset();
```

- Exactly the reverse of init: sync, commands, swapchain, device, context.
- Before this, `cleanup` calls `wait_for_idle()` (line 124). You may not destroy anything the GPU is still using.

[Device.cpp:161](../../src/renderer/Pipeline/Device/Device.cpp) and
[VulkanContext.cpp:55](../../src/renderer/VulkanContext/VulkanContext.cpp)

```cpp
void Device::cleanup() {
    // Persist + destroy the pipeline cache before the device (pipelines that used
    // it were already destroyed by their subsystems' cleanup).
    if (m_pipelineCache != VK_NULL_HANDLE) {
        savePipelineCache();
        vkDestroyPipelineCache(m_device, m_pipelineCache, nullptr);
        m_pipelineCache = VK_NULL_HANDLE;
    }
    // Destroy the allocator (and thus its pooled device memory) before the
    // logical device it was created from.
    if (m_allocator != nullptr) {
        vmaDestroyAllocator(m_allocator);
        m_allocator = nullptr;
    }
    vkDestroyDevice(m_device, nullptr);
}
```

```cpp
void VulkanContext::cleanup() {
    vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    if (kEnableValidationLayers) { DestroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr); }
    vkDestroyInstance(m_instance, nullptr);
}
```

- Inside each class the rule repeats: cache and allocator before the device; surface and messenger before the
  instance.
- The pattern: every `vkCreateX` has a `vkDestroyX`, and every `init` has a `cleanup`.

---

## Part C: Rigor

### C1. Handles are opaque

**Definition (spec, "Object Model").** Vulkan objects are referred to by *handles*. There are two kinds:

- **Dispatchable** handles: `VkInstance`, `VkPhysicalDevice`, `VkDevice`, `VkQueue`, `VkCommandBuffer`. Each is a
  pointer to an opaque type. The loader uses the first word behind the pointer to find the right driver.
- **Non-dispatchable** handles: everything else (`VkSurfaceKHR`, `VkSwapchainKHR`, `VkImage`, `VkFence`...). Each is
  a 64-bit value whose meaning is private to the driver.

You may copy, compare and store a handle. You may not read through it. `VK_NULL_HANDLE` is the "no object" value.

What this means: a handle is a claim ticket, and the object it names lives in the driver until you destroy it.

### C2. The dependency DAG and reverse destruction

Write $A \to B$ when **$B$ is created from $A$**, or uses $A$ for its whole life. The startup objects form a
directed acyclic graph (DAG):

```mermaid
graph TD
    I["VkInstance (VulkanContext)"]
    DM["VkDebugUtilsMessengerEXT (VulkanContext, Debug only)"]
    SF["VkSurfaceKHR (VulkanContext)"]
    PD["VkPhysicalDevice (Device, queried not created)"]
    D["VkDevice (Device)"]
    Q["VkQueue graphics and present (Device)"]
    A["VmaAllocator (Device)"]
    PC["VkPipelineCache (Device)"]
    SC["VkSwapchainKHR (Swapchain)"]
    IM["VkImage x N (owned by swapchain)"]
    IV["VkImageView x N (Swapchain)"]
    CP["VkCommandPool (CommandManager)"]
    CB["VkCommandBuffer x 2 (CommandManager)"]
    F["VkFence x 2 (SyncObjects)"]
    S["VkSemaphore x (2 + N) (SyncObjects)"]
    I --> DM
    I --> SF
    I --> PD
    PD --> D
    SF --> D
    D --> Q
    D --> A
    D --> PC
    D --> SC
    SF --> SC
    SC --> IM
    IM --> IV
    D --> CP
    CP --> CB
    D --> F
    D --> S
```

The edge $SF \to D$ is a *use*, not a parent: the device is not created from the surface, but Swish needs the
surface to choose the GPU and the present family.

**Claim.** If objects are created in an order $o_1, o_2, \dots, o_n$ that respects every edge, then destroying them
in the order $o_n, \dots, o_1$ never destroys a parent while a child is alive.

**Proof.** Take any edge $A \to B$. $B$ is made from $A$, so $A$ must exist first:

$$\text{create}(A) < \text{create}(B).$$

Reversing the order flips every inequality:

$$\text{destroy}(B) < \text{destroy}(A).$$

So $B$ is always gone before $A$. This holds for every edge, so no child outlives its parent. $\blacksquare$

A creation order that respects every edge is called a **topological order**. Reverse creation order is therefore a
**reverse topological order**. Swish's `cleanup` is exactly that (B8).

Two exceptions you must know:

- Some children are destroyed **implicitly** by their parent: command buffers die with their pool, swapchain images
  die with the swapchain, queues die with the device. You must not destroy those yourself.
- Destruction also needs the GPU to be done with the object. The DAG covers *structure*; `vkDeviceWaitIdle`
  (`wait_for_idle()`) covers *time*.

What this means: tear down in the exact reverse of how you built, after the GPU is idle, and nothing is left
pointing at something already gone.

### C3. Queue families are a capability bitmask

`VkQueueFamilyProperties::queueFlags` is a set encoded in bits:

| Bit | Value | Meaning |
|---|---|---|
| `VK_QUEUE_GRAPHICS_BIT` | `0x1` | can draw |
| `VK_QUEUE_COMPUTE_BIT` | `0x2` | can run compute shaders |
| `VK_QUEUE_TRANSFER_BIT` | `0x4` | can copy |
| `VK_QUEUE_SPARSE_BINDING_BIT` | `0x8` | can bind sparse memory |

A family's flags $f$ is the sum (bitwise OR) of its skills. The test "has graphics" is

$$f \mathbin{\&} \texttt{0x1} \neq 0.$$

Worked examples (checked in Python):

| `queueFlags` | Skills | `flags & 0x1` | Graphics? |
|---|---|---|---|
| `0x7` | graphics, compute, transfer | 1 | yes |
| `0xF` | all four | 1 | yes |
| `0x6` | compute, transfer | 0 | no (an "async compute" family) |
| `0x4` | transfer only | 0 | no (a "DMA" family) |

Presentation is **not** a bit. It depends on the surface, so it has its own query:
`vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &ok)`.

What this means: a family is a set of skills, and `&` with one bit asks "is this skill in the set?".

### C4. Swapchain image count

Let $m$ = `minImageCount` and $M$ = `maxImageCount`, with $M = 0$ meaning "no limit". Swish requests

$$
n = \begin{cases} m + 1 & \text{if } M = 0 \\ \min(m + 1,\ M) & \text{if } M > 0. \end{cases}
$$

**Why $+1$.** The spec (`vkAcquireNextImageKHR`) says the app can hold at most $n - m + 1$ images at once
without risking an endless wait. The rest belong to the presentation engine.

$$n = m \Rightarrow n - m + 1 = 1, \qquad n = m + 1 \Rightarrow n - m + 1 = 2.$$

With one image the app can render into one frame and then must wait for the engine to give one back. With two, it
can draw the next frame while the previous one waits to be shown.

Worked examples (checked in Python, using the exact code):

| $m$ | $M$ | $n$ |
|---|---|---|
| 2 | 3 | 3 |
| 3 | 3 | 3 (clamped) |
| 2 | 0 | 3 |
| 3 | 8 | 4 |
| 2 | 2 | 2 (clamped) |

The driver may still create more than $n$; Swish reads the real count back. What MoltenVK reports for $m$ and $M$
on your Mac is not printed by the code today. To find it, print `imageCount` after line 65 of
[Swapchain.cpp](../../src/renderer/Swapchain/Swapchain.cpp) (question 4 below).

What this means: ask for one spare plate, but never more than the kitchen allows.

### C5. Extent clamping

Let $(w, h)$ be the framebuffer size in pixels. If `currentExtent.width` $= 2^{32} - 1 = 4\,294\,967\,295$
(`UINT32_MAX`), the surface lets the app choose, and Swish uses

$$
w' = \operatorname{clamp}(w,\ w_{\min},\ w_{\max}), \qquad h' = \operatorname{clamp}(h,\ h_{\min},\ h_{\max}),
$$

$$
\operatorname{clamp}(x, a, b) = \min(\max(x, a),\ b).
$$

Otherwise it must use `currentExtent` as given. Each axis is clamped on its own, so the aspect ratio can change if
one axis hits a limit.

Pixels versus points: a window that is $1280 \times 800$ points on a Retina display with scale $s = 2$ has a
framebuffer of $2560 \times 1600$ pixels. Asking GLFW for the *window* size instead would give a swapchain a
quarter of the right area ($\tfrac{1}{s^2} = \tfrac14$), which looks blurry.

What this means: the picture must be exactly the window's pixel size, and within what the surface allows.

### C6. Present modes, vsync and frame time

Let the display refresh at $f$ Hz. One refresh lasts

$$T = \frac{1}{f}, \qquad f = 60\ \text{Hz} \Rightarrow T = \frac{1000}{60}\ \text{ms} \approx 16.67\ \text{ms}.$$

In FIFO, a new image can only appear at a vblank. Suppose one frame takes $t$ ms to produce. It reaches the screen at
the first vblank after it is done. In the steady state, the on-screen interval is

$$T_{\text{shown}} = \left\lceil \frac{t}{T} \right\rceil T.$$

Steps for $t = 17$ ms at 60 Hz: $t / T = 17 / 16.67 = 1.02$; the ceiling is 2; so $T_{\text{shown}} = 2T = 33.33$ ms,
which is 30 fps. Missing the vblank by 0.33 ms halves the frame rate.

| $t$ (ms) | $\lceil t/T \rceil$ | shown every (ms) | fps |
|---|---|---|---|
| 10 | 1 | 16.67 | 60 |
| 16 | 1 | 16.67 | 60 |
| 17 | 2 | 33.33 | 30 |
| 25 | 2 | 33.33 | 30 |
| 34 | 3 | 50.00 | 20 |

(At 120 Hz, $T = 8.33$ ms; at 144 Hz, $T = 6.94$ ms. All checked in Python.)

This simple model assumes the frame time is steady. Real frames vary, so you see a mix of 16.67 and 33.33 ms. That
mix is **stutter**.

**The modes compared** (from the spec's definitions of `VkPresentModeKHR`):

| Mode | When a new image is shown | Tearing | Latency | GPU load | Always available |
|---|---|---|---|---|---|
| `IMMEDIATE` | at once, mid-scan if needed | yes | lowest | uncapped | no |
| `MAILBOX` | next vblank; a newer image **replaces** the waiting one | no | low (at most about one refresh of waiting) | uncapped, renders frames never shown | no |
| `FIFO` (Swish) | next free vblank, in queue order | no | higher: a full queue adds waiting | capped at $f$ | **yes** (spec requires it) |
| `FIFO_RELAXED` | like FIFO, but a late image is shown at once | only when late | like FIFO | capped | no |

**FIFO latency, rough model.** With $N$ swapchain images, one is on screen, so up to $N - 1$ can wait in the queue.
If the renderer is faster than the display, the queue fills. A new image then waits behind the others, up to about

$$(N - 1)\,T \quad\Rightarrow\quad N = 3,\ f = 60: \ 2 \times 16.67 = 33.33\ \text{ms}$$

on top of the time to render it. This is an estimate, not a spec guarantee; drivers differ.

What this means: FIFO never tears and saves power, but a frame that is a little late costs a whole refresh, and a
full queue adds input lag.

### C7. How many objects, and why those sizes

Let $F$ = `MAX_FRAMES_IN_FLIGHT` $= 2$ and $N$ = swapchain image count.

| Object | Count | Sized by |
|---|---|---|
| Command buffers | $F$ | frames in flight |
| Fences (`m_inFlightFences`) | $F$ | frames in flight |
| `imageAvailable` semaphores | $F$ | frames in flight |
| `renderFinished` semaphores | $N$ | swapchain images |

Total sync objects $= 2F + N$. With $N = 3$: $2 \cdot 2 + 3 = 7$.

The reason for the split is P3's topic. In one line: CPU-side work is recycled per frame slot, but a semaphore
handed to `vkQueuePresentKHR` stays busy until **that image** is presented, so it must be per image.

What this means: things the CPU reuses each frame come in $F$ copies; the thing tied to presentation comes in $N$
copies.

### C8. Why one VMA allocator

The spec lets an implementation cap the number of live `VkDeviceMemory` allocations at
`maxMemoryAllocationCount`, and only guarantees that cap is at least $4096$. A scene with thousands of buffers and
textures would hit it if each had its own allocation. VMA allocates a few large blocks and hands out pieces. One
allocator for the whole renderer means one view of all GPU memory. P7 goes deeper.

What this means: you cannot afford one `vkAllocateMemory` per object, so a storeroom manager hands out shelves.

### C9. Explicit versus implicit

In OpenGL, the **context** is one big hidden state machine. The driver picks the GPU, creates queues, owns the
back buffer, decides when to sync, and validates every call at run time. That costs CPU time on every draw, and it
makes costs hard to predict (a driver may compile a shader on your 500th draw).

Vulkan moves those choices to the app, at startup:

| Decision | OpenGL | Vulkan (Swish) |
|---|---|---|
| Which GPU | driver | `Device::rateDevice` |
| Which queues | one hidden queue | `findQueueFamilies`, `vkGetDeviceQueue` |
| Back buffers | driver | `Swapchain` (count, format, mode, size) |
| Memory | driver | VMA |
| Sync | driver, implicit | fences and semaphores you create |
| Error checks | every call, always | validation layer, only when you load it |

The driver gains: no guessing, little per-call checking, and work that can be recorded on many threads. The app
pays: about a thousand lines before the first triangle.

What this means: Vulkan is fast and predictable because it makes you say everything the driver used to guess.

---

## Part D: Intuition, derived

1. **Suppose there were no instance.** Then there is no place to load validation layers or the portability flag
   before any GPU is touched, and no list of GPUs to choose from. So we need a root object that exists before any
   device: the instance.
2. **Suppose the device were created before the surface.** Then `rateDevice` cannot ask "can this GPU present to
   this window?". On a laptop with two GPUs, you might pick one wired to no display. So the surface must come first,
   and present support is checked per family, per surface.
3. **Suppose the swapchain had one image.** Then the screen reads the same image the GPU is writing. You see half of
   one frame and half of the next: tearing. With two or more images, one is shown while another is drawn. So we need
   a ring of images, and one spare (C4) so the app rarely waits.
4. **Suppose we had one command buffer.** Then the CPU cannot record frame 2 while the GPU still runs frame 1; it
   must wait. CPU and GPU take turns, and each is idle half the time. So we keep $F = 2$ command buffers, and a
   fence per buffer to know when it is free again.
5. **Suppose we destroyed the device first at shutdown.** Then every `vkDestroyFence(device, ...)` is called with a
   dead device, and the allocator frees memory into nothing. So destruction must follow the reverse topological
   order (C2), after the GPU is idle.

---

## Check yourself

Write your guess first, then open the answer.

1. What is the difference between `VkInstance`, `VkPhysicalDevice` and `VkDevice`?

> [!success]- Answer
> The instance is your app's connection to Vulkan (loader, layers). A physical device is a real GPU that the
> instance lists; you only query it. A logical device is the session you create on one GPU, with the queues,
> features and extensions you chose. Almost every later object is made from the `VkDevice`.

2. What is a **queue family**? Why does Swish ask for a graphics queue *and* a present queue?

> [!success]- Answer
> A group of queues with the same capability flags. Drawing needs `VK_QUEUE_GRAPHICS_BIT`; showing an image in a
> window needs present support for that surface, which is a separate per-family query. They may be different
> families on some GPUs, so Swish finds both. If they are the same, it creates one queue and both handles point to it.

3. What is a **surface**, and why does it need the GLFW window?

> [!success]- Answer
> `VkSurfaceKHR` is the platform window as Vulkan sees it. Vulkan core knows nothing about windows; GLFW knows the
> native window (Cocoa, Wayland, X11) and wraps it with `glfwCreateWindowSurface`.

4. What is the **swapchain**? How many images does it hold on your machine? (Add a print, or read it in the code.)

> [!success]- Answer
> A ring of presentable images owned by the presentation engine. Swish requests `minImageCount + 1`, clamped by
> `maxImageCount` ([Swapchain.cpp:24](../../src/renderer/Swapchain/Swapchain.cpp)), then reads the real count back.
> The number on your machine you must print yourself, for example `m_images.size()` after line 65. Commonly 3.

5. What does the **present mode** choose between? Which one does Swish prefer, and what does that do to frame rate?

> [!success]- Answer
> It chooses when a finished image is shown: at once (IMMEDIATE, may tear), at the next vblank replacing any waiting
> image (MAILBOX), or at the next vblank in queue order (FIFO). Swish always picks FIFO. The frame rate is capped at
> the refresh rate, and a frame that misses a vblank waits for the next one (60 to 30 fps at 60 Hz).

6. Why is the number of command buffers equal to `MAX_FRAMES_IN_FLIGHT` ([RendererConfig.h:13](../../src/renderer/RendererConfig.h)) and not to the number of swapchain images?

> [!success]- Answer
> A command buffer is CPU-recorded work for one frame. The CPU only records ahead by `MAX_FRAMES_IN_FLIGHT` frames,
> guarded by one fence each. Which swapchain image a frame draws into is decided later, at acquire time, and is
> independent of the frame slot. So the buffers follow frames, not images.

7. `SyncObjects::init` takes both `framesInFlight` and `swapchainImageCount`. Which objects are sized by which? Write down a guess for why; P3 answers it.

> [!success]- Answer
> Fences and `imageAvailable` semaphores: `framesInFlight`. `renderFinished` semaphores: `swapchainImageCount`.
> The present engine keeps a `renderFinished` semaphore busy until that image is shown, so reusing it per frame slot
> could re-signal it while still pending (see C7 and P3).

8. A GPU reports queue families with flags `0x6`, `0x7` and `0x4`. Which can Swish use as the graphics family? Which one does `findQueueFamilies` pick?

> [!success]- Answer
> Only `0x7` has bit `0x1`. It is the only graphics family, so it is picked whatever its position. (If several
> qualified, the loop without `break` would keep the last one.)

9. `minImageCount = 2`, `maxImageCount = 2`. How many images does Swish request? And with `maxImageCount = 0`?

> [!success]- Answer
> $\min(3, 2) = 2$. With $M = 0$ there is no limit, so $2 + 1 = 3$.

10. A frame takes 9 ms on a 120 Hz display with FIFO. What frame rate do you see? And at 7 ms?

> [!success]- Answer
> $T = 8.33$ ms. $\lceil 9 / 8.33 \rceil = 2$, so 16.67 ms per frame, 60 fps. At 7 ms, $\lceil 0.84 \rceil = 1$,
> so 120 fps.

11. On a Linux box with only a software CPU device (for example lavapipe, type `CPU`), would Swish start? Why?

> [!success]- Answer
> No. `rateDevice` gives 0 to anything not discrete or integrated, unless the vendor bonus applies, and lavapipe is
> not AMD or NVIDIA. The test `score > bestScore` with `bestScore = 0` rejects it, so `init` throws "no suitable GPU
> found".

12. Someone moves `m_swapchain->cleanup(...)` to after `m_device->cleanup()`. What breaks?

> [!success]- Answer
> `vkDestroyImageView` and `vkDestroySwapchainKHR` take the `VkDevice`, which is already destroyed. That is
> undefined behaviour: a crash, or a validation error in a Debug build. It breaks the reverse topological order (C2).

13. Why must the fences be created with `VK_FENCE_CREATE_SIGNALED_BIT`?

> [!success]- Answer
> The frame loop waits on the slot's fence before recording. On the very first frame nothing was submitted, so an
> unsignalled fence would never signal; `waitForFence` would time out after 5 s and throw.

14. You run `make debug` and see no validation messages. Does that mean your Vulkan calls are valid?

> [!success]- Answer
> No. `make debug` is RelWithDebInfo, which defines `NDEBUG`, so `kEnableValidationLayers` is false and the layer is
> never loaded. Build with `-DCMAKE_BUILD_TYPE=Debug` to check.

15. On a Mac, what happens if you delete the `SWISH_BACKEND_APPLE` block in `createInstance`?

> [!success]- Answer
> With current loaders, MoltenVK is a portability implementation and is hidden unless the app enables
> `VK_KHR_portability_enumeration` and sets the portability flag. `vkEnumeratePhysicalDevices` returns zero devices
> (or instance creation fails with `VK_ERROR_INCOMPATIBLE_DRIVER`), so Swish cannot start.

---

## Draw it

A tree: instance at the top, then surface and physical device, then device, then queues, swapchain (with its
images), command pool (with its buffers), fences and semaphores. Write the Swish class that owns each one next
to it.

Then check yourself against the DAG in C2. Extra: number each node in creation order, and write the destruction
number next to it. The two numbers should add up to the same total for every node.

## Explain it (out loud, code closed)

- Name the objects created in `Renderer::init` before the first frame, in order, and say what each one is for in
  one sentence.
- What is a validation layer, and where does Swish turn it on?
- Why must the surface exist before the device is picked? (two reasons)
- Why is destruction the reverse of creation? Say the one-line proof.
- What is FIFO, and what happens to the frame rate when a frame takes 17 ms at 60 Hz?

> [!question] Interview nugget: Graphics engine team
> "Why does Vulkan make you pick a physical device and create queues yourself, when OpenGL did that for you?
> What does the driver gain?"

> [!question] Interview nugget: GPU driver team
> "An app creates its swapchain with `minImageCount + 1` images and FIFO. The user reports 30 fps on a 60 Hz panel
> even though GPU time is 17 ms. Explain the number, and name two ways to fix it without changing the shaders."

---

## Guided references

Read in this order. Each item says what to read and which question it answers.

1. **Khronos Vulkan tutorial**, [Introduction](https://docs.vulkan.org/tutorial/latest/00_Introduction.html), then
   the "Overview" chapter and the "Drawing a triangle / Setup" chapters (base code, instance, validation layers,
   physical devices and queue families, logical device and queues). Answers: what each object is, in the same order
   Swish creates them. Swish's `Device` and `Swapchain` code is close to this tutorial.
2. Same tutorial, the "Presentation" chapters (window surface, swap chain, image views). Answers: where the
   `minImageCount + 1` rule, the format choice and the extent clamp come from.
3. **vkguide.dev**, [home](https://vkguide.dev/), chapter 1 (initialization). Answers: how a modern engine does the
   same setup with helper libraries and VMA. Compare its choices with Swish's.
4. **Vulkan guide**, [Queues](https://docs.vulkan.org/guide/latest/queues.html). Answers: what queue families are
   on real GPUs, and why dedicated compute and transfer families exist.
5. **Vulkan guide**, [WSI](https://docs.vulkan.org/guide/latest/wsi.html). Answers: surfaces, swapchains and present
   modes, in more depth than the tutorial.
6. **Vulkan guide**, [Validation overview](https://docs.vulkan.org/guide/latest/validation_overview.html). Answers:
   what a layer is and what valid-usage rules (VUIDs) are.
7. **Vulkan guide**, [Common pitfalls](https://docs.vulkan.org/guide/latest/common_pitfalls.html). Answers: which
   beginner mistakes Khronos sees most often; compare them with the warnings on this page.
8. **Vulkan spec**, [index](https://docs.vulkan.org/spec/latest/index.html): look up "Object Model" (handles,
   object lifetime) and the `VkPresentModeKHR` definition. Answers: the exact rules behind C1, C2 and C6. One thing
   at a time; it is a reference, not a book.
9. **Ref pages**, for example [VkDevice](https://docs.vulkan.org/refpages/latest/refpages/source/VkDevice.html).
   Pattern: `https://docs.vulkan.org/refpages/latest/refpages/source/<Name>.html`. Answers: one function's
   parameters and valid-usage rules when the code confuses you.
10. **VMA documentation**, [home](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/), the
    "Quick start" page. Answers: why one allocator, and what `vmaCreateAllocator` needs. (P7 goes deeper.)
11. **Swish's own** [docs/architecture.md](../../docs/architecture.md) and
    [src/renderer/README.md](../../src/renderer/README.md). Read last. Answers: how Swish names and owns these
    objects. If a doc and the code disagree, the code is right.
