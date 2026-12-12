// #include <vulkan/vulkan.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>
#include <cstdlib>
#include <vector>
#include <cstring>
#include <map>

const uint32_t WIDTH = 800; // 32 - фіксована ширина 32 біти
const uint32_t HEIGHT = 600;

const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation" // допомагає виявляти неправильне використання ресурсів чи порушення вимог api
};

// перевірка визначення макросу NDEBUG, обробка коду
#ifdef NDEBUG
    const bool enableValidationLayers = false;
#else
    const bool enableValidationLayers = true;
#endif

bool checkValidationLayerSupport() {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr); // другий аргумент позначає куди передається інформація

    std::vector<VkLayerProperties> availableLayers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

    for (const char* layerName : validationLayers) {
        bool layerFound = false;

        for (const auto& layerProperties : availableLayers) {
            // порівняння чи два рядки однакові, якщо так - повертається 0, що свідчить про успішний пошук шарів перевірки
            if (strcmp(layerName, layerProperties.layerName) == 0) {
                layerFound = true;
                break;
            }
        }
        if (!layerFound) {
            return false;
        }
    }

    return true;
}

class HelloTriangleApplication {
public:
    void run() {
        initWindow();
        initVulkan();
        mainLoop();
        cleanup();
    }
private:
    GLFWwindow *window;
    VkInstance instance;

    void createInstance() {
        if (enableValidationLayers && !checkValidationLayerSupport()) {
            throw std::runtime_error("Validation layers requested, but not available!");
        }

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; // тип інформаційної структури
        appInfo.pApplicationName = "Hello Triangle";
        appInfo.pEngineName = "No Engine"; // відсутній ігровий рушій
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0); // створення власного рушія рендерингу
        appInfo.apiVersion = VK_API_VERSION_1_0;

        VkInstanceCreateInfo createInfo{}; // описує параметри створення екземпляру з посиланням на інформацію про застосунок
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;

        // створення беззнакової змінної зі значенням 0
        uint32_t glfwExtensionsCount = 0;
        uint32_t extensionsCount = 0;
        // дає змогу дізнатися які розширення екземпляра доступні в системі
        vkEnumerateInstanceExtensionProperties(nullptr, &extensionsCount, nullptr);
        // вектор для зберігання розширень
        std::vector<VkExtensionProperties> extensions(extensionsCount);
        const char** glfwExtensions;

        glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionsCount);

        std::cout << "available extensions:\n";

        for (const auto& extension : extensions) {
            std::cout << "\t" << extension.extensionName << "\n";
        }

        // повідомляє скільки розширень потрібно увімкнути під час створення екземпляра
        createInfo.enabledExtensionCount = glfwExtensionsCount;
        // передає список назв розширень які потрібно увімкнути
        createInfo.ppEnabledExtensionNames = glfwExtensions;
        if (enableValidationLayers) {
            createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size()); // static_cast - форматування типу
            createInfo.ppEnabledLayerNames = validationLayers.data();
        }
        else {
            // кількість шарів які потрібно увімкнути під час створення
            createInfo.enabledLayerCount = 0;
        }

        VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);

        if (vkCreateInstance(&createInfo, nullptr, &instance) !=VK_SUCCESS) {
            throw std::runtime_error("failed to create an instance!");
        }
    }

    void initVulkan() {
        createInstance();
        pickPhysicalDevice();
    }
    void mainLoop() {
        // створюється event поки вікно не закрите чи не сталась помилка
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
        }
    }
    void cleanup() {
        vkDestroyInstance(instance, nullptr);

        glfwDestroyWindow(window);

        glfwTerminate();
    }

    void initWindow() {
        glfwInit();

        // визначає графічний api пов'язаний з контекстом вікна/GLFW не повинен створювати контекст OpenGL або OpenGL ES
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // функція задає параметр, який буде використаний під час наступного створення вікна
        // керування можливістю зміни розміру вікна/логічне значення "ні"
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        // створюється звичайне не повноекранне вікно
        window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan", nullptr, nullptr);
    }

    // bool isDeviceSuitable(VkPhysicalDevice device) {
    //     VkPhysicalDeviceProperties deviceProperties;
    //     VkPhysicalDeviceFeatures deviceFeatures;
    //     vkGetPhysicalDeviceProperties(device, &deviceProperties);
    //     vkGetPhysicalDeviceFeatures(device, &deviceFeatures);
    //
    //     виведення інформації у консоль
    //     std::cout << "GPU: " << deviceProperties.deviceName << "\n";
    //     std::cout << "Type: " << deviceProperties.deviceType << "\n";
    //     std::cout << "Geometry shader: " << deviceFeatures.geometryShader << "\n";
    //
    //     перша умова повернення перевіряє чи є пристрій інтегрованою відеокартою, друга - перевіряє чи підтримує пристрій геометричні шейдери
    //     return deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU && deviceFeatures.geometryShader;
    // }

    void pickPhysicalDevice() {
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

        if (deviceCount == 0) {
            throw std::runtime_error("failed to find GPUs with Vulkan support!");
        }

        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

        // for (const auto& device : devices) {
        //     if (isDeviceSuitable(device)) {
        //         physicalDevice = device;
        //         break;
        //     }
        // }

        // if (physicalDevice == VK_NULL_HANDLE) { перевіряє чи не вибрано пристрій
        //     throw std::runtime_error("failed to find a suitable GPU!");
        // }

        // використання впорядкованої мапи щоб автоматично сортувати кандидатів за зростанням балів
        std::multimap<int, VkPhysicalDevice> candidates;

        for (const auto& device : devices) {
            int score = rateDeviceSuitability(device);
            candidates.insert(std::make_pair(score, device));
        }

        // перевірка чи найкращий кандидат підходить взагалі
        if (candidates.rbegin() -> first > 0) {
            physicalDevice = candidates.rbegin() -> second;
        } else {
            throw std::runtime_error("failed to find a suitable GPU!");
        }
    }

    int rateDeviceSuitability(VkPhysicalDevice device) {
        VkPhysicalDeviceProperties deviceProperties;
        VkPhysicalDeviceFeatures deviceFeatures;
        vkGetPhysicalDeviceProperties(device, &deviceProperties); // перевірка характеристик графічного пристрою
        vkGetPhysicalDeviceFeatures(device, &deviceFeatures); // перевірка можливостей, які підтримує графічний пристрій

        int score = 0;

        // інтегровані GPU мають значну перевагу в продуктивності (в даному випадку)
        if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) {
            score += 1000;
        }

        // максимальний можливий розмір текстур впливає на якість графіки
        score += deviceProperties.limits.maxImageDimension2D;

        // програма не працюватиме без геометричних шейдерів
        if (!deviceFeatures.geometryShader) {
            return 0;
        }

        return score;
    }
};

int main() {
    HelloTriangleApplication app;

    try {
        app.run();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}