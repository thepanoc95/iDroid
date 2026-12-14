// SPDX-License-Identifier: GPL-3.0-or-later

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vulkan/vulkan.h>

static void print_version(const char *label, uint32_t version) {
    printf("%s=%u.%u.%u\n", label, VK_VERSION_MAJOR(version), VK_VERSION_MINOR(version),
           VK_VERSION_PATCH(version));
}

static const char *device_type(VkPhysicalDeviceType type) {
    switch (type) {
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return "integrated-gpu";
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return "discrete-gpu";
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return "virtual-gpu";
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        return "cpu";
    default:
        return "other";
    }
}

static int has_extension(const VkExtensionProperties *extensions, uint32_t count,
                         const char *name) {
    for (uint32_t i = 0; i < count; ++i) {
        if (strcmp(extensions[i].extensionName, name) == 0) {
            return 1;
        }
    }
    return 0;
}

#define FEATURE(features, name) \
    printf("  " #name "=%s\n", (features).name ? "true" : "false")

static void print_core_features(const VkPhysicalDeviceFeatures *f) {
    puts("features-vulkan-1.0:");
    FEATURE(*f, robustBufferAccess);
    FEATURE(*f, fullDrawIndexUint32);
    FEATURE(*f, imageCubeArray);
    FEATURE(*f, independentBlend);
    FEATURE(*f, geometryShader);
    FEATURE(*f, tessellationShader);
    FEATURE(*f, sampleRateShading);
    FEATURE(*f, dualSrcBlend);
    FEATURE(*f, logicOp);
    FEATURE(*f, multiDrawIndirect);
    FEATURE(*f, drawIndirectFirstInstance);
    FEATURE(*f, depthClamp);
    FEATURE(*f, depthBiasClamp);
    FEATURE(*f, fillModeNonSolid);
    FEATURE(*f, depthBounds);
    FEATURE(*f, wideLines);
    FEATURE(*f, largePoints);
    FEATURE(*f, alphaToOne);
    FEATURE(*f, multiViewport);
    FEATURE(*f, samplerAnisotropy);
    FEATURE(*f, textureCompressionETC2);
    FEATURE(*f, textureCompressionASTC_LDR);
    FEATURE(*f, textureCompressionBC);
    FEATURE(*f, occlusionQueryPrecise);
    FEATURE(*f, pipelineStatisticsQuery);
    FEATURE(*f, vertexPipelineStoresAndAtomics);
    FEATURE(*f, fragmentStoresAndAtomics);
    FEATURE(*f, shaderTessellationAndGeometryPointSize);
    FEATURE(*f, shaderImageGatherExtended);
    FEATURE(*f, shaderStorageImageExtendedFormats);
    FEATURE(*f, shaderStorageImageMultisample);
    FEATURE(*f, shaderStorageImageReadWithoutFormat);
    FEATURE(*f, shaderStorageImageWriteWithoutFormat);
    FEATURE(*f, shaderUniformBufferArrayDynamicIndexing);
    FEATURE(*f, shaderSampledImageArrayDynamicIndexing);
    FEATURE(*f, shaderStorageBufferArrayDynamicIndexing);
    FEATURE(*f, shaderStorageImageArrayDynamicIndexing);
    FEATURE(*f, shaderClipDistance);
    FEATURE(*f, shaderCullDistance);
    FEATURE(*f, shaderFloat64);
    FEATURE(*f, shaderInt64);
    FEATURE(*f, shaderInt16);
    FEATURE(*f, sparseBinding);
    FEATURE(*f, sparseResidencyBuffer);
    FEATURE(*f, sparseResidencyImage2D);
    FEATURE(*f, sparseResidencyImage3D);
    FEATURE(*f, sparseResidency2Samples);
    FEATURE(*f, sparseResidency4Samples);
    FEATURE(*f, sparseResidency8Samples);
    FEATURE(*f, sparseResidency16Samples);
    FEATURE(*f, sparseResidencyAliased);
    FEATURE(*f, variableMultisampleRate);
    FEATURE(*f, inheritedQueries);
}

static void print_vulkan11_features(const VkPhysicalDeviceVulkan11Features *f) {
    puts("features-vulkan-1.1:");
    FEATURE(*f, storageBuffer16BitAccess);
    FEATURE(*f, uniformAndStorageBuffer16BitAccess);
    FEATURE(*f, storagePushConstant16);
    FEATURE(*f, storageInputOutput16);
    FEATURE(*f, multiview);
    FEATURE(*f, multiviewGeometryShader);
    FEATURE(*f, multiviewTessellationShader);
    FEATURE(*f, variablePointersStorageBuffer);
    FEATURE(*f, variablePointers);
    FEATURE(*f, protectedMemory);
    FEATURE(*f, samplerYcbcrConversion);
    FEATURE(*f, shaderDrawParameters);
}

static int print_device(VkPhysicalDevice device, uint32_t index) {
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(device, &properties);

    printf("\ndevice[%u]:\n", index);
    print_version("  api-version", properties.apiVersion);
    printf("  driver-version=%u\n", properties.driverVersion);
    printf("  vendor-id=0x%04x\n", properties.vendorID);
    printf("  device-id=0x%04x\n", properties.deviceID);
    printf("  device-type=%s\n", device_type(properties.deviceType));
    printf("  device-name=%s\n", properties.deviceName);

    uint32_t extension_count = 0;
    VkResult result = vkEnumerateDeviceExtensionProperties(device, NULL, &extension_count, NULL);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vulkan-probe: device[%u] extension count failed: %d\n", index, result);
        return 1;
    }
    VkExtensionProperties *extensions =
        calloc(extension_count ? extension_count : 1, sizeof(*extensions));
    if (!extensions) {
        fprintf(stderr, "vulkan-probe: out of memory enumerating extensions\n");
        return 1;
    }
    result = vkEnumerateDeviceExtensionProperties(device, NULL, &extension_count, extensions);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vulkan-probe: device[%u] extension list failed: %d\n", index, result);
        free(extensions);
        return 1;
    }
    puts("extensions:");
    for (uint32_t i = 0; i < extension_count; ++i) {
        printf("  %s (revision %u)\n", extensions[i].extensionName,
               extensions[i].specVersion);
    }
    if (properties.apiVersion >= VK_API_VERSION_1_1 &&
        has_extension(extensions, extension_count, VK_KHR_DRIVER_PROPERTIES_EXTENSION_NAME)) {
        VkPhysicalDeviceDriverProperties driver_properties = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES,
        };
        VkPhysicalDeviceProperties2 properties2 = {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
            .pNext = &driver_properties,
        };
        vkGetPhysicalDeviceProperties2(device, &properties2);
        printf("driver-name=%s\n", driver_properties.driverName);
        printf("driver-info=%s\n", driver_properties.driverInfo);
    }

    VkPhysicalDeviceVulkan11Features features11 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
    };
    VkPhysicalDeviceFeatures2 features = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = properties.apiVersion >= VK_API_VERSION_1_1 ? &features11 : NULL,
    };
    vkGetPhysicalDeviceFeatures2(device, &features);
    print_core_features(&features.features);
    if (properties.apiVersion >= VK_API_VERSION_1_1) {
        print_vulkan11_features(&features11);
    }

    printf("limits:\n");
    printf("  max-compute-work-group-invocations=%u\n",
           properties.limits.maxComputeWorkGroupInvocations);
    printf("  max-compute-work-group-size=%u,%u,%u\n",
           properties.limits.maxComputeWorkGroupSize[0],
           properties.limits.maxComputeWorkGroupSize[1],
           properties.limits.maxComputeWorkGroupSize[2]);
    printf("  max-compute-work-group-count=%u,%u,%u\n",
           properties.limits.maxComputeWorkGroupCount[0],
           properties.limits.maxComputeWorkGroupCount[1],
           properties.limits.maxComputeWorkGroupCount[2]);
    printf("  max-image-dimension-2d=%u\n", properties.limits.maxImageDimension2D);
    printf("  max-color-attachments=%u\n", properties.limits.maxColorAttachments);
    printf("  max-bound-descriptor-sets=%u\n", properties.limits.maxBoundDescriptorSets);
    printf("  max-push-constants-size=%u\n", properties.limits.maxPushConstantsSize);
    printf("  min-storage-buffer-offset-alignment=%llu\n",
           (unsigned long long)properties.limits.minStorageBufferOffsetAlignment);

    free(extensions);
    return 0;
}

int main(void) {
    uint32_t loader_version = VK_API_VERSION_1_0;
    VkResult result = vkEnumerateInstanceVersion(&loader_version);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vulkan-probe: vkEnumerateInstanceVersion failed: %d\n", result);
        return 1;
    }
    print_version("loader-api-version", loader_version);
    if (loader_version < VK_API_VERSION_1_1) {
        fprintf(stderr, "vulkan-probe: this probe needs a Vulkan 1.1 instance loader\n");
        return 1;
    }

    VkApplicationInfo application = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "iDroid Vulkan capability probe",
        .applicationVersion = 1,
        .pEngineName = "iDroid",
        .engineVersion = 1,
        .apiVersion = VK_API_VERSION_1_1,
    };
    VkInstanceCreateInfo create_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &application,
    };
    VkInstance instance = VK_NULL_HANDLE;
    result = vkCreateInstance(&create_info, NULL, &instance);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vulkan-probe: vkCreateInstance failed: %d\n", result);
        return 1;
    }

    uint32_t device_count = 0;
    result = vkEnumeratePhysicalDevices(instance, &device_count, NULL);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vulkan-probe: device count failed: %d\n", result);
        vkDestroyInstance(instance, NULL);
        return 1;
    }
    if (device_count == 0) {
        puts("no physical devices exposed by this Vulkan loader");
        vkDestroyInstance(instance, NULL);
        return 2;
    }

    VkPhysicalDevice *devices = calloc(device_count, sizeof(*devices));
    if (!devices) {
        fprintf(stderr, "vulkan-probe: out of memory enumerating devices\n");
        vkDestroyInstance(instance, NULL);
        return 1;
    }
    result = vkEnumeratePhysicalDevices(instance, &device_count, devices);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vulkan-probe: device list failed: %d\n", result);
        free(devices);
        vkDestroyInstance(instance, NULL);
        return 1;
    }

    int status = 0;
    printf("physical-device-count=%u\n", device_count);
    for (uint32_t i = 0; i < device_count; ++i) {
        status |= print_device(devices[i], i);
    }
    free(devices);
    vkDestroyInstance(instance, NULL);
    return status ? 1 : 0;
}
