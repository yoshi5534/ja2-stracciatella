// The choice between Jagged Alliance 2 and Unfinished Business in the app's
// preferences (NSUserDefaults), which the Settings app shows through
// Settings.bundle. Only built for iOS.
#include "UB_Startup.h"

#include <CoreFoundation/CoreFoundation.h>

static CFStringRef CreateKey()
{
	return CFStringCreateWithCString(kCFAllocatorDefault, UB::SETTINGS_KEY, kCFStringEncodingUTF8);
}

UB::StoredChoice UB::LoadStoredChoice()
{
	CFStringRef const key = CreateKey();
	CFPropertyListRef const value = CFPreferencesCopyAppValue(key, kCFPreferencesCurrentApplication);
	CFRelease(key);
	if (value == nullptr) return StoredChoice::Ask;

	// The Settings app stores the string of the multi value, see Root.plist
	char buffer[16] = "";
	if (CFGetTypeID(value) != CFStringGetTypeID() ||
		!CFStringGetCString(static_cast<CFStringRef>(value), buffer, sizeof(buffer), kCFStringEncodingUTF8))
	{
		buffer[0] = '\0';
	}
	CFRelease(value);
	return StoredChoiceFromValue(buffer);
}

void UB::StoreChoice(Campaign const campaign)
{
	CFStringRef const key = CreateKey();
	CFStringRef const value = CFStringCreateWithCString(kCFAllocatorDefault, SettingsValueOf(campaign), kCFStringEncodingUTF8);
	CFPreferencesSetAppValue(key, value, kCFPreferencesCurrentApplication);
	CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
	CFRelease(value);
	CFRelease(key);
}
