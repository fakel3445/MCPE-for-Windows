/*
 * One blocking HTTP(S) request through the system's URL loading (used by Gamespace
 * from its worker thread). Objective-C 1.0 so that it builds with the 10.4 tools.
 */
#import <Foundation/Foundation.h>
#include <stdlib.h>
#include <string.h>
#include "MacHost.h"

int macHttpRequest(const char* url, const void* body, int bodyLen, const char* contentType,
		const char* cookie, char** out, int* outLen, int* errorCode)
{
	NSAutoreleasePool* pool = [[NSAutoreleasePool alloc] init];
	int status = 0;
	*out = NULL;
	*outLen = 0;
	*errorCode = 0;

	NSURL* u = [NSURL URLWithString:[NSString stringWithUTF8String:url]];
	if (u) {
		NSMutableURLRequest* req = [NSMutableURLRequest requestWithURL:u
			cachePolicy:NSURLRequestReloadIgnoringCacheData timeoutInterval:30.0];
		NSHTTPURLResponse* response = nil;
		NSError* error = nil;
		NSData* data;

		[req setHTTPShouldHandleCookies:NO];
		[req setValue:@"Mozilla/5.0 (Macintosh; Intel Mac OS X) GamespaceMCPE/1.0" forHTTPHeaderField:@"User-Agent"];
		if (cookie && *cookie)
			[req setValue:[NSString stringWithUTF8String:cookie] forHTTPHeaderField:@"Cookie"];
		if (body) {
			[req setHTTPMethod:@"POST"];
			if (contentType)
				[req setValue:[NSString stringWithUTF8String:contentType] forHTTPHeaderField:@"Content-Type"];
			[req setHTTPBody:[NSData dataWithBytes:body length:bodyLen]];
		}
		data = [NSURLConnection sendSynchronousRequest:req returningResponse:(NSURLResponse**)&response error:&error];
		if (data && response) {
			status = (int)[response statusCode];
			*outLen = (int)[data length];
			*out = (char*)malloc(*outLen ? *outLen : 1);
			if (*out) memcpy(*out, [data bytes], *outLen);
			else *outLen = 0;
		} else if (error) {
			*errorCode = (int)[error code];
		}
	}
	[pool release];
	return status;
}
