#pragma once

#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <IOKit/hid/IOHIDManager.h>
#include "../Shared/Dynamic.inc"
#include "../Shared/HID.inc"

/* ========================================================================== */
/* macOS CGEventTap + HIToolbox + IOKit IOHIDManager (Zero SDL, Zero Globals) */
/* ========================================================================== */

#define COSMERON_MACRO_INTERNAL_INPUT_MAC_HID_ELEMENTS                         \
  (MODULE_CONST(Input, Limit, MAX_BUTTONS) +                                   \
   MODULE_CONST(Input, Limit, MAX_AXES) +                                      \
   MODULE_CONST(Input, Limit, MAX_HATS))

typedef struct MODULE_ITYPE(Input, MacHIDDevice) {
  IOHIDDeviceRef device;
  CFArrayRef elements;
  IOHIDElementRef inputs[COSMERON_MACRO_INTERNAL_INPUT_MAC_HID_ELEMENTS];
  unsigned kinds[COSMERON_MACRO_INTERNAL_INPUT_MAC_HID_ELEMENTS];
  unsigned indices[COSMERON_MACRO_INTERNAL_INPUT_MAC_HID_ELEMENTS];
  unsigned count;
  bool seen;
} MODULE_ITYPE(Input, MacHIDDevice);

typedef struct MODULE_ITYPE(Input, MacBackend) {
  void *graphics;
  void *foundation;
  void *carbon;
  void *kit;
  TISInputSourceRef (*copyLayout)(void);
  void *(*layoutProperty)(TISInputSourceRef, CFStringRef);
  const UInt8 *(*dataBytes)(CFDataRef);
  OSStatus (*translate)(const UCKeyboardLayout *, UInt16, UInt16, UInt32,
                        UInt32, OptionBits, UInt32 *, UniCharCount,
                        UniCharCount *, UniChar *);
  UInt8 (*keyboardType)(void);
  CFStringRef layoutPropertyKey;
  MODULE_ENUM(Input, Key) logicalKeys[MODULE_CONST(Input, Key, COUNT)];
  CFMachPortRef tap;
  CFRunLoopSourceRef source;
  CFRunLoopRef loop;
  CFStringRef mode;
  bool ready;
  CFMachPortRef (*createTap)(CGEventTapLocation, CGEventTapPlacement,
                             CGEventTapOptions, CGEventMask, CGEventTapCallBack,
                             void *);
  void (*enableTap)(CFMachPortRef, bool);
  bool (*preflight)(void);
  CGEventRef (*createEvent)(CGEventSourceRef);
  CGPoint (*location)(CGEventRef);
  int64_t (*integer)(CGEventRef, CGEventField);
  double (*number)(CGEventRef, CGEventField);
  bool (*key)(CGEventSourceStateID, CGKeyCode);
  bool (*button)(CGEventSourceStateID, CGMouseButton);
  void (*release)(CFTypeRef);
  CFTypeRef (*retain)(CFTypeRef);
  CFStringRef (*string)(CFAllocatorRef, const char *, CFStringEncoding);
  CFRunLoopRef (*currentLoop)(void);
  CFRunLoopSourceRef (*createSource)(CFAllocatorRef, CFMachPortRef, CFIndex);
  void (*addSource)(CFRunLoopRef, CFRunLoopSourceRef, CFRunLoopMode);
  void (*removeSource)(CFRunLoopRef, CFRunLoopSourceRef, CFRunLoopMode);
  SInt32 (*run)(CFRunLoopMode, CFTimeInterval, Boolean);
  /* IOKit HID */
  IOHIDManagerRef hidManager;
  CFStringRef hidMode;
  bool hidReady;
  IOHIDManagerRef (*hidCreate)(CFAllocatorRef, IOOptionBits);
  void (*hidMatch)(IOHIDManagerRef, CFArrayRef);
  IOReturn (*hidOpen)(IOHIDManagerRef, IOOptionBits);
  IOReturn (*hidClose)(IOHIDManagerRef, IOOptionBits);
  void (*hidSchedule)(IOHIDManagerRef, CFRunLoopRef, CFStringRef);
  void (*hidUnschedule)(IOHIDManagerRef, CFRunLoopRef, CFStringRef);
  CFSetRef (*hidDevices)(IOHIDManagerRef);
  Boolean (*hidConforms)(IOHIDDeviceRef, uint32_t, uint32_t);
  IOReturn (*hidDeviceOpen)(IOHIDDeviceRef, IOOptionBits);
  IOReturn (*hidDeviceClose)(IOHIDDeviceRef, IOOptionBits);
  CFArrayRef (*hidElements)(IOHIDDeviceRef, CFDictionaryRef, IOOptionBits);
  IOHIDElementType (*hidType)(IOHIDElementRef);
  uint32_t (*hidPage)(IOHIDElementRef);
  uint32_t (*hidUsage)(IOHIDElementRef);
  CFIndex (*hidMinimum)(IOHIDElementRef);
  CFIndex (*hidMaximum)(IOHIDElementRef);
  Boolean (*hidRelative)(IOHIDElementRef);
  IOReturn (*hidValue)(IOHIDDeviceRef, IOHIDElementRef, IOHIDValueRef *);
  CFIndex (*hidInteger)(IOHIDValueRef);
  CFTypeRef (*hidProperty)(IOHIDDeviceRef, CFStringRef);
  CFTypeID (*typeID)(CFTypeRef);
  CFTypeID (*numberID)(void);
  CFTypeID (*stringID)(void);
  Boolean (*cfNumber)(CFNumberRef, CFNumberType, void *);
  Boolean (*cfText)(CFStringRef, char *, CFIndex, CFStringEncoding);
  CFNumberRef (*cfNewNumber)(CFAllocatorRef, CFNumberType, const void *);
  CFDictionaryRef (*cfDictionary)(CFAllocatorRef, const void **, const void **,
                                  CFIndex, const CFDictionaryKeyCallBacks *,
                                  const CFDictionaryValueCallBacks *);
  CFArrayRef (*cfArray)(CFAllocatorRef, const void **, CFIndex,
                        const CFArrayCallBacks *);
  CFIndex (*cfArrayCount)(CFArrayRef);
  const void *(*cfArrayValue)(CFArrayRef, CFIndex);
  void (*cfSetApply)(CFSetRef, CFSetApplierFunction, void *);
  MODULE_ITYPE(Input, MacHIDDevice)
      hidSlots[MODULE_CONST(Input, Limit, DEVICE_CAPACITY)];
  MODULE_ITYPE(Input, BackendSink) *currentSink;
} MODULE_ITYPE(Input, MacBackend);

typedef struct MODULE_ITYPE(Input, MacHIDDiscoverCtx) {
  MODULE_ITYPE(Input, BackendSink) *sink;
  MODULE_ITYPE(Input, MacBackend) *mac;
} MODULE_ITYPE(Input, MacHIDDiscoverCtx);

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, MacKey)(
    unsigned nativeCode) {
#define COSMERON_MACRO_INTERNAL_INPUT_MAC_KEY_EMIT(NAME, MAC_CODE)             \
  if ((MAC_CODE) >= 0 && nativeCode == (unsigned)(MAC_CODE)) {                 \
    return MODULE_CONST(Input, Key, NAME);                                     \
  }
#define COSMERON_MACRO_INTERNAL_INPUT_MAC_KEY(ROW)                             \
  COSMERON_MACRO_INTERNAL_INPUT_MAC_KEY_EMIT(INPUT_PHYSICAL_KEY_GET(NAME, ROW), \
                                             INPUT_PHYSICAL_KEY_GET(MAC, ROW))
  INPUT_PHYSICAL_KEY_TABLE(COSMERON_MACRO_INTERNAL_INPUT_MAC_KEY)
#undef COSMERON_MACRO_INTERNAL_INPUT_MAC_KEY
#undef COSMERON_MACRO_INTERNAL_INPUT_MAC_KEY_EMIT
  return MODULE_CONST(Input, Key, UNKNOWN);
}

static inline MODULE_ENUM(Input, Key) MODULE_IFUNC(Input, MacLogical)(
    const MODULE_ITYPE(Input, MacBackend) *s, unsigned code,
    MODULE_ENUM(Input, Key) physical) {
  TISInputSourceRef source;
  CFDataRef data;
  UniChar chars[4];
  UniCharCount length = 0;
  UInt32 dead = 0U;
  OSStatus status;
  if (!s->copyLayout || !s->layoutProperty || !s->dataBytes || !s->translate ||
      !s->layoutPropertyKey) {
    return physical;
  }
  if (physical >= MODULE_CONST(Input, Key, KEYPAD_0) &&
      physical <= MODULE_CONST(Input, Key, KEYPAD_EQUAL)) {
    return physical;
  }
  source = s->copyLayout();
  if (!source) {
    return physical;
  }
  data = (CFDataRef)s->layoutProperty(source, s->layoutPropertyKey);
  if (!data) {
    s->release(source);
    return physical;
  }
  status = s->translate(
      (const UCKeyboardLayout *)s->dataBytes(data), (UInt16)code,
      kUCKeyActionDisplay, 0U, s->keyboardType ? s->keyboardType() : 0U,
      kUCKeyTranslateNoDeadKeysMask, &dead, 4, &length, chars);
  s->release(source);
  if (status != noErr || length != 1) {
    return physical;
  }
  if (chars[0] >= 'a' && chars[0] <= 'z') {
    return (MODULE_ENUM(Input, Key))(MODULE_CONST(Input, Key, A) + chars[0] -
                                     'a');
  }
  if (chars[0] >= 'A' && chars[0] <= 'Z') {
    return (MODULE_ENUM(Input, Key))(MODULE_CONST(Input, Key, A) + chars[0] -
                                     'A');
  }
  if (chars[0] >= '0' && chars[0] <= '9') {
    return (MODULE_ENUM(Input, Key))(MODULE_CONST(Input, Key, DIGIT_0) +
                                     chars[0] - '0');
  }
  switch (chars[0]) {
  case '-':
    return MODULE_CONST(Input, Key, MINUS);
  case '=':
    return MODULE_CONST(Input, Key, EQUAL);
  case '[':
    return MODULE_CONST(Input, Key, LEFT_BRACKET);
  case ']':
    return MODULE_CONST(Input, Key, RIGHT_BRACKET);
  case ';':
    return MODULE_CONST(Input, Key, SEMICOLON);
  case ',':
    return MODULE_CONST(Input, Key, COMMA);
  case '.':
    return MODULE_CONST(Input, Key, PERIOD);
  case '/':
    return MODULE_CONST(Input, Key, SLASH);
  default:
    return physical;
  }
}

static CGEventRef MODULE_IFUNC(Input, MacEvent)(
    CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *userInfo) {
  MODULE_ITYPE(Input, MacBackend) *s =
      (MODULE_ITYPE(Input, MacBackend) *)userInfo;
  MODULE_ITYPE(Input, BackendSink) *sink = s != NULL ? s->currentSink : NULL;
  (void)proxy;
  if (sink == NULL) {
    return event;
  }
  if (type == kCGEventTapDisabledByTimeout ||
      type == kCGEventTapDisabledByUserInput) {
    if (s->tap) {
      s->enableTap(s->tap, true);
    }
    if (sink->events != NULL) {
      ++sink->events->dropped;
    }
    return event;
  }
  if (type == kCGEventKeyDown || type == kCGEventKeyUp ||
      type == kCGEventFlagsChanged) {
    unsigned code = (unsigned)s->integer(event, kCGKeyboardEventKeycode);
    MODULE_ENUM(Input, Key) physical = MODULE_IFUNC(Input, MacKey)(code);
    MODULE_ENUM(Input, Key) key;
    bool down = (type == kCGEventFlagsChanged)
                    ? s->key(kCGEventSourceStateCombinedSessionState,
                             (CGKeyCode)code)
                    : (type == kCGEventKeyDown);
    bool repeat = (type == kCGEventKeyDown) &&
                  (s->integer(event, kCGKeyboardEventAutorepeat) != 0);
    if (down) {
      s->logicalKeys[physical] =
          MODULE_IFUNC(Input, MacLogical)(s, code, physical);
    }
    key = s->logicalKeys[physical];
    MODULE_FUNC(Input, Keyboard, SetSourceKey)(
        sink->keyboard, 0U, key, physical, down, repeat, sink->unfocused,
        sink->events);
  } else if (type == kCGEventScrollWheel) {
    float x = (float)s->number(event, kCGScrollWheelEventFixedPtDeltaAxis2);
    float y = (float)s->number(event, kCGScrollWheelEventFixedPtDeltaAxis1);
    MODULE_FUNC(Input, Mouse, AddScroll)(sink->mouse, x, y, sink->events);
  } else if (type == kCGEventMouseMoved || type == kCGEventLeftMouseDragged ||
             type == kCGEventRightMouseDragged ||
             type == kCGEventOtherMouseDragged) {
    MODULE_FUNC(Input, Mouse, AddDelta)(
        sink->mouse, (float)s->integer(event, kCGMouseEventDeltaX),
        (float)s->integer(event, kCGMouseEventDeltaY), sink->events);
  } else {
    unsigned button = (unsigned)s->integer(event, kCGMouseEventButtonNumber);
    bool down = (type == kCGEventLeftMouseDown ||
                 type == kCGEventRightMouseDown ||
                 type == kCGEventOtherMouseDown);
    if (type == kCGEventLeftMouseDown || type == kCGEventLeftMouseUp ||
        type == kCGEventRightMouseDown || type == kCGEventRightMouseUp ||
        type == kCGEventOtherMouseDown || type == kCGEventOtherMouseUp) {
      MODULE_FUNC(Input, Mouse, SetButton)(
          sink->mouse, (MODULE_ENUM(Input, MouseButton))button, down,
          sink->events);
    }
  }
  return event;
}

static inline void MODULE_IFUNC(Input, MacHIDClose)(
    MODULE_ITYPE(Input, BackendSink) *sink,
    MODULE_ITYPE(Input, MacBackend) *s, size_t slot) {
  MODULE_ITYPE(Input, MacHIDDevice) *n = &s->hidSlots[slot];
  if (!n->device) {
    return;
  }
  if (n->elements) {
    s->release(n->elements);
  }
  (void)s->hidDeviceClose(n->device, 0);
  s->release(n->device);
  memset(n, 0, sizeof(*n));
  if (sink != NULL) {
    MODULE_IFUNC(Input, SinkDisconnectController)(sink, slot);
  }
}

static inline CFTypeRef MODULE_IFUNC(Input, MacHIDProperty)(
    MODULE_ITYPE(Input, MacBackend) *s, IOHIDDeviceRef device,
    const char *name) {
  CFStringRef key = s->string(NULL, name, kCFStringEncodingUTF8);
  CFTypeRef value = key ? s->hidProperty(device, key) : NULL;
  if (key) {
    s->release(key);
  }
  return value;
}

static inline uint16_t MODULE_IFUNC(Input, MacHIDIdentifier)(
    MODULE_ITYPE(Input, MacBackend) *s, IOHIDDeviceRef device,
    const char *name) {
  CFTypeRef value = MODULE_IFUNC(Input, MacHIDProperty)(s, device, name);
  int32_t number = 0;
  if (value && s->typeID(value) == s->numberID()) {
    (void)s->cfNumber((CFNumberRef)value, kCFNumberSInt32Type, &number);
  }
  return (number > 0 && number <= UINT16_MAX) ? (uint16_t)number : 0U;
}

static inline void MODULE_IFUNC(Input, MacHIDDiscover)(const void *object,
                                                       void *context) {
  MODULE_ITYPE(Input, MacHIDDiscoverCtx) *ctx =
      (MODULE_ITYPE(Input, MacHIDDiscoverCtx) *)context;
  MODULE_ITYPE(Input, BackendSink) *sink = ctx->sink;
  MODULE_ITYPE(Input, MacBackend) *s = ctx->mac;
  IOHIDDeviceRef device = (IOHIDDeviceRef)object;
  MODULE_ITYPE(Input, MacHIDDevice) *n;
  MODULE_TYPE(Input, Controller) *ctrl;
  CFIndex count;
  CFTypeRef product;
  size_t slot;
  char name[MODULE_CONST(Input, Limit, NAME_CAPACITY)] = "HID controller";
  for (slot = 0U; slot < sink->deviceCapacity; ++slot) {
    if (s->hidSlots[slot].device == device) {
      s->hidSlots[slot].seen = true;
      return;
    }
  }
  if (!s->hidConforms(device, 1U, 4U) && !s->hidConforms(device, 1U, 5U) &&
      !s->hidConforms(device, 1U, 8U)) {
    return;
  }
  for (slot = 0U; slot < sink->deviceCapacity; ++slot) {
    if (!sink->controllers[slot].connected) {
      break;
    }
  }
  if (slot == sink->deviceCapacity ||
      s->hidDeviceOpen(device, 0) != kIOReturnSuccess) {
    return;
  }
  n = &s->hidSlots[slot];
  n->device = (IOHIDDeviceRef)s->retain(device);
  n->seen = true;
  n->elements = s->hidElements(device, NULL, 0);
  if (!n->elements) {
    MODULE_IFUNC(Input, MacHIDClose)(sink, s, slot);
    return;
  }
  product = MODULE_IFUNC(Input, MacHIDProperty)(s, device, "Product");
  if (product && s->typeID(product) == s->stringID()) {
    (void)s->cfText((CFStringRef)product, name, (CFIndex)sizeof(name),
                    kCFStringEncodingUTF8);
  }
  ctrl = MODULE_IFUNC(Input, SinkConnectController)(sink, slot, name);
  if (ctrl == NULL) {
    MODULE_IFUNC(Input, MacHIDClose)(sink, s, slot);
    return;
  }
  ctrl->vendor = MODULE_IFUNC(Input, MacHIDIdentifier)(s, device, "VendorID");
  ctrl->product = MODULE_IFUNC(Input, MacHIDIdentifier)(s, device, "ProductID");
  count = s->cfArrayCount(n->elements);
  for (CFIndex i = 0;
       i < count && n->count < COSMERON_MACRO_INTERNAL_INPUT_MAC_HID_ELEMENTS;
       ++i) {
    IOHIDElementRef element = (IOHIDElementRef)s->cfArrayValue(n->elements, i);
    IOHIDElementType type = s->hidType(element);
    uint32_t page = s->hidPage(element);
    uint32_t usage = s->hidUsage(element);
    unsigned kind;
    unsigned index;
    if (type != kIOHIDElementTypeInput_Button &&
        type != kIOHIDElementTypeInput_Axis &&
        type != kIOHIDElementTypeInput_Misc) {
      continue;
    }
    if (s->hidRelative(element)) {
      continue;
    }
    if (page == 9U &&
        ctrl->buttonCount < MODULE_CONST(Input, Limit, MAX_BUTTONS)) {
      kind = 0U;
      index = ctrl->buttonCount++;
    } else if (MODULE_IFUNC(Input, HIDAxis)(page, usage) &&
               ctrl->axisCount < MODULE_CONST(Input, Limit, MAX_AXES)) {
      kind = 1U;
      index = ctrl->axisCount++;
    } else if (page == 1U && usage == 0x39U &&
               ctrl->hatCount < MODULE_CONST(Input, Limit, MAX_HATS)) {
      kind = 2U;
      index = ctrl->hatCount++;
    } else {
      continue;
    }
    n->inputs[n->count] = element;
    n->kinds[n->count] = kind;
    n->indices[n->count++] = index;
  }
  if (n->count == 0U) {
    MODULE_IFUNC(Input, MacHIDClose)(sink, s, slot);
  }
}

static inline bool MODULE_IFUNC(Input, MacStart)(
    MODULE_ITYPE(Input, MacBackend) *s) {
  if (s->ready) {
    return true;
  }
  s->graphics = dlopen(
      "/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics",
      RTLD_LOCAL | RTLD_LAZY);
  s->foundation = dlopen(
      "/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation",
      RTLD_LOCAL | RTLD_LAZY);
  if (s->graphics == NULL || s->foundation == NULL) {
    return false;
  }
#define COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(LIB, FIELD, NAME)               \
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->LIB, s->FIELD, NAME);                 \
  if (!s->FIELD) {                                                             \
    return false;                                                              \
  }
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, createTap,
                                         "CGEventTapCreate");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, enableTap,
                                         "CGEventTapEnable");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, createEvent,
                                         "CGEventCreate");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, location,
                                         "CGEventGetLocation");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, integer,
                                         "CGEventGetIntegerValueField");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, number,
                                         "CGEventGetDoubleValueField");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, key,
                                         "CGEventSourceKeyState");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(graphics, button,
                                         "CGEventSourceButtonState");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, retain, "CFRetain");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, release, "CFRelease");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, string,
                                         "CFStringCreateWithCString");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, currentLoop,
                                         "CFRunLoopGetCurrent");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, createSource,
                                         "CFMachPortCreateRunLoopSource");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, addSource,
                                         "CFRunLoopAddSource");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, removeSource,
                                         "CFRunLoopRemoveSource");
  COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD(foundation, run, "CFRunLoopRunInMode");
#undef COSMERON_MACRO_INTERNAL_INPUT_MAC_LOAD
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->graphics, s->preflight,
                                      "CGPreflightListenEventAccess");
  s->carbon = dlopen("/System/Library/Frameworks/Carbon.framework/Frameworks/"
                     "HIToolbox.framework/HIToolbox",
                     RTLD_LOCAL | RTLD_LAZY);
  if (s->carbon != NULL) {
    CFStringRef *property =
        (CFStringRef *)dlsym(s->carbon, "kTISPropertyUnicodeKeyLayoutData");
    s->layoutPropertyKey = property ? *property : NULL;
    COSMERON_MACRO_INTERNAL_INPUT_DLSYM(
        s->carbon, s->copyLayout, "TISCopyCurrentKeyboardLayoutInputSource");
    COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->carbon, s->layoutProperty,
                                        "TISGetInputSourceProperty");
    COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->carbon, s->translate,
                                        "UCKeyTranslate");
    COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->carbon, s->keyboardType,
                                        "LMGetKbdType");
    COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->foundation, s->dataBytes,
                                        "CFDataGetBytePtr");
  }
  s->loop = s->currentLoop();
  s->mode = s->string(NULL, "CosmeronInput", kCFStringEncodingUTF8);
  if (!s->mode) {
    return false;
  }
  s->ready = true;
  return true;
}

static inline bool MODULE_IFUNC(Input, MacHIDStart)(
    MODULE_ITYPE(Input, MacBackend) *s) {
  if (s->hidReady) {
    return true;
  }
  if (s->foundation == NULL) {
    s->foundation = dlopen(
        "/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation",
        RTLD_LOCAL | RTLD_LAZY);
  }
  s->kit = dlopen("/System/Library/Frameworks/IOKit.framework/IOKit",
                  RTLD_LOCAL | RTLD_LAZY);
  if (s->kit == NULL || s->foundation == NULL) {
    return false;
  }
#define COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(LIB, FIELD, NAME)               \
  COSMERON_MACRO_INTERNAL_INPUT_DLSYM(s->LIB, s->FIELD, NAME);                 \
  if (!s->FIELD) {                                                             \
    return false;                                                              \
  }
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidCreate, "IOHIDManagerCreate");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(
      kit, hidMatch, "IOHIDManagerSetDeviceMatchingMultiple");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidOpen, "IOHIDManagerOpen");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidClose, "IOHIDManagerClose");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidSchedule,
                                         "IOHIDManagerScheduleWithRunLoop");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(
      kit, hidUnschedule, "IOHIDManagerUnscheduleFromRunLoop");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidDevices,
                                         "IOHIDManagerCopyDevices");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidConforms,
                                         "IOHIDDeviceConformsTo");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidDeviceOpen,
                                         "IOHIDDeviceOpen");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidDeviceClose,
                                         "IOHIDDeviceClose");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidElements,
                                         "IOHIDDeviceCopyMatchingElements");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidType, "IOHIDElementGetType");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidPage,
                                         "IOHIDElementGetUsagePage");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidUsage, "IOHIDElementGetUsage");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidMinimum,
                                         "IOHIDElementGetLogicalMin");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidMaximum,
                                         "IOHIDElementGetLogicalMax");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidRelative,
                                         "IOHIDElementIsRelative");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidValue, "IOHIDDeviceGetValue");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidInteger,
                                         "IOHIDValueGetIntegerValue");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(kit, hidProperty,
                                         "IOHIDDeviceGetProperty");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, typeID, "CFGetTypeID");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, numberID,
                                         "CFNumberGetTypeID");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, stringID,
                                         "CFStringGetTypeID");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfNumber,
                                         "CFNumberGetValue");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfText,
                                         "CFStringGetCString");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfNewNumber,
                                         "CFNumberCreate");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfDictionary,
                                         "CFDictionaryCreate");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfArray, "CFArrayCreate");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfArrayCount,
                                         "CFArrayGetCount");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfArrayValue,
                                         "CFArrayGetValueAtIndex");
  COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD(foundation, cfSetApply,
                                         "CFSetApplyFunction");
#undef COSMERON_MACRO_INTERNAL_INPUT_HID_LOAD
  s->hidManager = s->hidCreate(NULL, 0);
  if (!s->hidManager) {
    return false;
  }
  s->hidMode = s->string(NULL, "CosmeronControllers", kCFStringEncodingUTF8);
  if (!s->hidMode) {
    return false;
  }
  s->hidSchedule(s->hidManager, s->currentLoop(), s->hidMode);
  if (s->hidOpen(s->hidManager, 0) != kIOReturnSuccess) {
    return false;
  }
  s->hidReady = true;
  return true;
}

static inline MODULE_ENUM(Input, BackendKind) MODULE_IFUNC(
    Input, Backend, Kind)(void) {
  return MODULE_CONST(Input, BackendKind, MACOS);
}

static inline void MODULE_IFUNC(Input, Backend, Destroy)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (backendState == NULL || *backendState == NULL) {
    return;
  }
  MODULE_ITYPE(Input, MacBackend) *s =
      (MODULE_ITYPE(Input, MacBackend) *)*backendState;
  for (size_t i = 0U; i < MODULE_CONST(Input, Limit, DEVICE_CAPACITY); ++i) {
    MODULE_IFUNC(Input, MacHIDClose)(sink, s, i);
  }
  if (s->hidManager) {
    if (s->loop && s->hidMode) {
      s->hidUnschedule(s->hidManager, s->loop, s->hidMode);
    }
    (void)s->hidClose(s->hidManager, 0);
    s->release(s->hidManager);
  }
  if (s->hidMode && s->release) {
    s->release(s->hidMode);
  }
  if (s->source && s->removeSource) {
    s->removeSource(s->loop, s->source, s->mode);
  }
  if (s->tap && s->enableTap) {
    s->enableTap(s->tap, false);
  }
  if (s->release) {
    if (s->source) {
      s->release(s->source);
    }
    if (s->tap) {
      s->release(s->tap);
    }
    if (s->mode) {
      s->release(s->mode);
    }
  }
  if (s->kit != NULL) {
    (void)dlclose(s->kit);
  }
  if (s->carbon != NULL) {
    (void)dlclose(s->carbon);
  }
  if (s->graphics != NULL) {
    (void)dlclose(s->graphics);
  }
  if (s->foundation != NULL) {
    (void)dlclose(s->foundation);
  }
  (void)MODULE_CALL(Memory, Alloc, Free, (backendState));
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Update)(
    MODULE_ITYPE(Input, BackendSink) *sink, void **backendState) {
  if (*backendState == NULL) {
    OPSTATUS allocStatus = MODULE_CALL(
        Memory, Alloc, ZeroBytes,
        (backendState, sizeof(MODULE_ITYPE(Input, MacBackend))));
    if (allocStatus != STATUS_CONST(SUCCESS)) {
      return allocStatus;
    }
  }
  MODULE_ITYPE(Input, MacBackend) *s =
      (MODULE_ITYPE(Input, MacBackend) *)*backendState;
  s->currentSink = sink;
  bool available = false;

  if (MODULE_IFUNC(Input, MacStart)(s) &&
      MODULE_IFUNC(Input, MacHIDStart)(s)) {
    unsigned budget = 64U;
    while (budget-- > 0U &&
           s->run(s->hidMode, 0.0, true) == kCFRunLoopRunHandledSource) {
    }
    CFSetRef devices = s->hidDevices(s->hidManager);
    for (size_t slot = 0U; slot < sink->deviceCapacity; ++slot) {
      s->hidSlots[slot].seen = false;
    }
    if (devices) {
      MODULE_ITYPE(Input, MacHIDDiscoverCtx) ctx = {sink, s};
      s->cfSetApply(devices, MODULE_IFUNC(Input, MacHIDDiscover), &ctx);
      s->release(devices);
    }
    for (size_t slot = 0U; slot < sink->deviceCapacity; ++slot) {
      MODULE_ITYPE(Input, MacHIDDevice) *n = &s->hidSlots[slot];
      MODULE_TYPE(Input, Controller) *ctrl = &sink->controllers[slot];
      if (!n->device) {
        continue;
      }
      if (!n->seen) {
        MODULE_IFUNC(Input, MacHIDClose)(sink, s, slot);
        continue;
      }
      available = true;
      for (unsigned i = 0U; i < n->count; ++i) {
        IOHIDValueRef value = NULL;
        IOHIDElementRef element = n->inputs[i];
        CFIndex integer;
        CFIndex minimum = s->hidMinimum(element);
        CFIndex maximum = s->hidMaximum(element);
        IOReturn status = s->hidValue(n->device, element, &value);
        if (status != kIOReturnSuccess || !value) {
          continue;
        }
        integer = s->hidInteger(value);
        if (n->kinds[i] == 0U) {
          MODULE_FUNC(Input, Controller, SetButton)(
              ctrl, n->indices[i], integer != 0, sink->unfocused, sink->events);
        } else if (n->kinds[i] == 1U) {
          MODULE_FUNC(Input, Controller, SetAxis)(
              ctrl, n->indices[i],
              MODULE_IFUNC(Input, HIDNormalize)((double)integer,
                                                (double)minimum,
                                                (double)maximum),
              sink->unfocused, sink->events);
        } else {
          MODULE_FUNC(Input, Controller, SetHat)(
              ctrl, n->indices[i],
              MODULE_IFUNC(Input, HIDHat)(integer, minimum, maximum),
              sink->unfocused, sink->events);
        }
      }
    }
    if (available) {
      *sink->capabilities |= MODULE_CONST(Input, Capability, CONTROLLERS);
    }
  }

  if (sink->captureMode == MODULE_CONST(Input, CaptureMode, APPLICATION)) {
    return available ? STATUS_CONST(SUCCESS) : STATUS_CONST(NOT_AVAILABLE);
  }
  if (!MODULE_IFUNC(Input, MacStart)(s)) {
    return available ? STATUS_CONST(SUCCESS) : STATUS_CONST(NOT_AVAILABLE);
  }
  if (!s->tap && (!s->preflight || s->preflight())) {
    CGEventMask mask =
        CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventKeyUp) |
        CGEventMaskBit(kCGEventFlagsChanged) |
        CGEventMaskBit(kCGEventLeftMouseDown) |
        CGEventMaskBit(kCGEventLeftMouseUp) |
        CGEventMaskBit(kCGEventRightMouseDown) |
        CGEventMaskBit(kCGEventRightMouseUp) |
        CGEventMaskBit(kCGEventOtherMouseDown) |
        CGEventMaskBit(kCGEventOtherMouseUp) |
        CGEventMaskBit(kCGEventMouseMoved) |
        CGEventMaskBit(kCGEventLeftMouseDragged) |
        CGEventMaskBit(kCGEventRightMouseDragged) |
        CGEventMaskBit(kCGEventOtherMouseDragged) |
        CGEventMaskBit(kCGEventScrollWheel);
    s->tap = s->createTap(kCGSessionEventTap, kCGHeadInsertEventTap,
                          kCGEventTapOptionListenOnly, mask,
                          MODULE_IFUNC(Input, MacEvent), s);
    if (s->tap) {
      s->source = s->createSource(NULL, s->tap, 0);
      if (s->source) {
        s->addSource(s->loop, s->source, s->mode);
      } else {
        s->release(s->tap);
        s->tap = NULL;
      }
    }
  }
  if (s->tap) {
    unsigned budget = 64U;
    while (budget-- > 0U &&
           s->run(s->mode, 0.0, true) == kCFRunLoopRunHandledSource) {
    }
    *sink->capabilities |= MODULE_CONST(Input, Capability, KEYBOARD) |
                           MODULE_CONST(Input, Capability, PHYSICAL_KEYS) |
                           MODULE_CONST(Input, Capability, SCROLL) |
                           MODULE_CONST(Input, Capability, PRECISE_SCROLL);
    if (s->copyLayout && s->layoutProperty && s->dataBytes && s->translate &&
        s->layoutPropertyKey) {
      *sink->capabilities |= MODULE_CONST(Input, Capability, LOGICAL_KEYS);
    }
    available = true;
  }
  {
    CGEventRef event = s->createEvent(NULL);
    if (event) {
      CGPoint point = s->location(event);
      MODULE_FUNC(Input, Mouse, SetPosition)(sink->mouse, (float)point.x,
                                             (float)point.y);
      s->release(event);
      *sink->capabilities |= MODULE_CONST(Input, Capability, POINTER_POSITION);
      available = true;
    }
    for (unsigned b = 0U; b < MODULE_CONST(Input, MouseButton, COUNT); ++b) {
      MODULE_FUNC(Input, Mouse, SetButton)(
          sink->mouse, (MODULE_ENUM(Input, MouseButton))b,
          s->button(kCGEventSourceStateCombinedSessionState, (CGMouseButton)b),
          sink->events);
    }
    *sink->capabilities |= MODULE_CONST(Input, Capability, MOUSE_BUTTONS);
  }
  return available ? STATUS_CONST(SUCCESS) : STATUS_CONST(NOT_AVAILABLE);
}

static inline OPSTATUS MODULE_IFUNC(Input, Backend, Rumble)(
    MODULE_ITYPE(Input, BackendSink) *sink, void *backendState, size_t slot,
    float low, float high, uint32_t ms) {
  (void)sink;
  (void)backendState;
  (void)slot;
  (void)low;
  (void)high;
  (void)ms;
  return STATUS_CONST(NOT_SUPPORTED);
}

/* EOF */
