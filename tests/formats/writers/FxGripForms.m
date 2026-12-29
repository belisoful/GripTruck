// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// The part of CppForms.cpp for the forms that FxGrip shares: presets and compressed payloads.
//
//   FxGripForms write <folder>
//   FxGripForms read <folder>
//   FxGripForms vectors -
#import <Foundation/Foundation.h>
#import <FxGrip/FxGripColorGamut.h>
#import <FxGrip/FxGripCurveLUT.h>
#import <FxGrip/FxGripFMM.h>
#import <FxGrip/FxGripImageBuffer.h>
#import <FxGrip/FxGripImageCompression.h>
#import <FxGrip/FxGripParticleRand.h>
#import <FxGrip/FxGripPreset.h>
#import <FxGrip/FxGripSpaceMotion.h>
#import <FxGrip/FxGripTimecode.h>
#import <FxGrip/FxGripURLWhitelist.h>

static NSData *TestPicture(void)
{
	NSMutableData *data = [NSMutableData dataWithLength:64 * 32 * 4];
	uint8_t *bytes = data.mutableBytes;
	for (NSUInteger i = 0; i < data.length; i++) {
		NSUInteger pixel = i / 4, channel = i % 4, column = pixel % 64 / 8, row = pixel / 64 / 8;
		bytes[i] = (uint8_t)(channel == 0 ? column : channel == 1 ? row : channel == 2 ? 64 : 255);
	}
	return data;
}

static FxGripImageBuffer *TestPhoto(void)
{
	return [[FxGripImageBuffer alloc] initWithBytes:TestPicture().bytes rowBytes:64 * 4 width:64 height:32 format:FxGripPixelFormatRGBA8U compression:FxGripCompressionJPEG quality:0.75f];
}

/*! What the picture looks like with another JPEG payload in the buffer. */
static const char *FoundInPhoto(NSData *payload)
{
	FxGripImageBuffer *photo = TestPhoto();
	[photo setValue:payload forKey:@"payload"];
	NSData *pixels = photo.pixelData, *expected = TestPicture();
	if (pixels.length != expected.length) {
		return "refused";
	}
	int largest = 0;
	for (NSUInteger i = 0; i < pixels.length; i++) {
		largest = MAX(largest, abs((int)((const uint8_t *)pixels.bytes)[i] - (int)((const uint8_t *)expected.bytes)[i]));
	}
	return largest == 0 ? "same" : largest <= 8 ? "close" : "other values";
}

static NSData *TestBlob(void)
{
	NSMutableData *data = [NSMutableData dataWithLength:8192];
	uint8_t *bytes = data.mutableBytes;
	for (NSUInteger i = 0; i < data.length; i++) {
		bytes[i] = (uint8_t)(i / 16);
	}
	return data;
}

static FxGripPreset *TestPreset(void)
{
	FxGripPreset *preset = [[FxGripPreset alloc] initWithPresetDictionary:@{}];
	preset.createdByParameterId = 7;
	preset.parameterValues = @{@"1": @0.5, @"2": @3, @"3": @YES, @"4": @"Größe & <Text>"};
	preset.parameterTags = @{@"1": @[@"look", @"size"]};
	preset.parameterMeta = @{@"1": @{@"note": @"kept"}};
	preset.framework = @"GripTruckTest";
	preset.uuid = @"6B0B2F0E-6D0A-4F0C-8E57-0C3C5A1B2D3E";
	preset.name = @"Warm";
	preset.tag = @"look";
	preset.createdTime = @"2026-12-29T12:00:00Z";
	preset.pluginAuthor = @"Author";
	preset.pluginLocalizedName = @"Plug-in";
	preset.pluginUuid = @"A0E3C6B4-9D6D-4C7E-8C39-5B1F1F6F2A11";
	preset.pluginVersion = @"1.2";
	preset.productId = @"com.example.product";
	preset.category = @"Looks";
	preset.thumbnailPath = @"warm.png";
	preset.previewPath = @"warm.mov";
	return preset;
}

static void PrintNumbers(NSString *name, const float *numbers, NSUInteger count)
{
	printf("%s", name.UTF8String);
	for (NSUInteger i = 0; i < count; i++) {
		printf("\t%.9g", numbers[i]);
	}
	printf("\n");
}

static void PrintMatrix(NSString *name, simd_float3x3 matrix)
{
	float rows[9];
	for (int i = 0; i < 9; i++) {
		rows[i] = matrix.columns[i % 3][i / 3];
	}
	PrintNumbers(name, rows, 9);
}

static simd_float4x4 Turned(float angle, simd_float3 at)
{
	return (simd_float4x4){{{cosf(angle), 0, -sinf(angle), 0}, {0, 1, 0, 0}, {sinf(angle), 0, cosf(angle), 0}, {at.x, at.y, at.z, 1}}};
}

static void PrintMotion(NSString *name, FxGripCameraMotion m)
{
	PrintNumbers(name, (const float[]){m.linearVelocity.x, m.linearVelocity.y, m.linearVelocity.z, m.angularVelocity.x, m.angularVelocity.y, m.angularVelocity.z}, 6);
}

enum { kPointCount = 6000 };
static float Points[4][kPointCount], Field[3][kPointCount];

static void PrintField(NSString *name)
{
	const int picked[] = {0, 2999, 5999};
	for (int i = 0; i < 3; i++) {
		int at = picked[i];
		PrintNumbers([NSString stringWithFormat:@"field %@ %d", name, at], (const float[]){Field[0][at], Field[1][at], Field[2][at]}, 3);
	}
}

static void SpaceVectors(void)
{
	const uint32_t indexes[] = {0, 1, 1000, 4294967295u};
	const double angles[] = {0, 0.5, 2, 4};
	for (int i = 0; i < 4; i++) {
		simd_float3 three = FxGripParticleRand3(indexes[i], 7, 2);
		PrintNumbers([NSString stringWithFormat:@"random %u", indexes[i]], (const float[]){FxGripParticleRand(indexes[i], 7, 1), three.x, three.y, three.z}, 4);
		float spread = FxGripParticleSpreadTangent(angles[i]);
		PrintNumbers([NSString stringWithFormat:@"spread %g", angles[i]], &spread, 1);
	}
	simd_float4x4 before = Turned(0.1f, simd_make_float3(0, 1, 5)), after = Turned(0.35f, simd_make_float3(0.5f, 1.25f, 4));
	PrintMotion(@"motion central", FxGripCameraMotionCentral(before, after, 0.04f));
	PrintMotion(@"motion forward", FxGripCameraMotionForward(before, after, 0.04f));
	PrintMotion(@"motion backward", FxGripCameraMotionBackward(before, after, 0.04f));
	for (uint32_t i = 0; i < kPointCount; i++) {
		simd_float3 at = FxGripParticleRand3(i, 3, 0);
		Points[0][i] = at.x;
		Points[1][i] = at.y;
		Points[2][i] = at.z;
		Points[3][i] = 1.0f / kPointCount;
	}
	FxGripFMMContext *context = FxGripFMMContextCreate();
	FxGripFMMParameters parameters = FxGripFMMDefaultParameters();
	FxGripFMMEvaluateField(context, &parameters, kPointCount, Points[0], Points[1], Points[2], Points[3], Field[0], Field[1], Field[2]);
	FxGripFMMContextDestroy(context);
	PrintField(@"multipole");
	FxGripFMMEvaluateFieldDirect(kPointCount, 1e-3f, Points[0], Points[1], Points[2], Points[3], Field[0], Field[1], Field[2]);
	PrintField(@"direct");
}

static void Vectors(void)
{
	SpaceVectors();
	const float bend[][2] = {{0, 0}, {0.25f, 0.4f}, {1, 1}}, steep[][2] = {{0.2f, 0.1f}, {0.3f, 0.9f}, {0.8f, 0.2f}}, point[][2] = {{0.5f, 0.7f}};
	const struct { NSString *name; const float (*points)[2]; unsigned long count; } curves[] = {{@"bend", bend, 3}, {@"steep", steep, 3}, {@"point", point, 1}, {@"none", NULL, 0}};
	for (int i = 0; i < 4; i++) {
		float lut[17];
		FxGripBuildCurveLUT(curves[i].points, curves[i].count, lut, 17);
		PrintNumbers([@"curve " stringByAppendingString:curves[i].name], lut, 17);
		FxGripBuildCurveLUTPeriodic(curves[i].points, curves[i].count, lut, 17);
		PrintNumbers([@"periodic curve " stringByAppendingString:curves[i].name], lut, 17);
	}
	const int64_t frames[] = {0, 1, 1799, 1800, 17981, 17982, 107892, 5000000, -1};
	for (NSInteger rate = 0; rate < 12; rate++) {
		CMTime duration = [FxGripTimecode frameDurationForRate:(FxGripFrameRate)rate];
		for (int drop = 0; drop < 2; drop++) {
			for (int i = 0; i < 9; i++) {
				NSString *text = [FxGripTimecode stringForTime:CMTimeMake(duration.value * frames[i], duration.timescale) frameDuration:duration dropFrame:drop == 1];
				printf("timecode %s%s%lld\t%s\n", FxGripTimecode.frameRateMenuEntries[(NSUInteger)rate].UTF8String, drop == 1 ? " drop " : " ", frames[i], text.UTF8String);
			}
		}
	}
	const struct { NSString *name; FxColorPrimaries primaries; } spaces[] = {{@"709", kFxColorPrimaries_Rec709}, {@"2020", kFxColorPrimaries_Rec2020}};
	for (int from = 0; from < 2; from++) {
		simd_float3 weights = FxGripLuminanceWeights(spaces[from].primaries);
		PrintNumbers([@"luminance " stringByAppendingString:spaces[from].name], (const float[]){weights.x, weights.y, weights.z}, 3);
		PrintMatrix([@"to XYZ " stringByAppendingString:spaces[from].name], FxGripRGBToXYZMatrix(spaces[from].primaries));
		PrintMatrix([@"from XYZ " stringByAppendingString:spaces[from].name], FxGripXYZToRGBMatrix(spaces[from].primaries));
		for (int to = 0; to < 2; to++) {
			PrintMatrix([NSString stringWithFormat:@"gamut %@ to %@", spaces[from].name, spaces[to].name], FxGripGamutConversionMatrix(spaces[from].primaries, spaces[to].primaries));
		}
	}
	const double values[] = {0.0, 0.002, 0.04045, 0.18, 0.5, 1.0, 2.0, -0.1};
	for (int i = 0; i < 8; i++) {
		float linear = FxGripSRGBToLinear((float)values[i]), encoded = FxGripLinearToSRGB((float)values[i]);
		PrintNumbers([NSString stringWithFormat:@"sRGB to linear %g", values[i]], &linear, 1);
		PrintNumbers([NSString stringWithFormat:@"linear to sRGB %g", values[i]], &encoded, 1);
	}
	for (NSString *pattern in @[@"*", @"https://*.example.com/*", @"example.com", @"*.example.com", @"http?://a/*", @"https://EXAMPLE.com/a"]) {
		for (NSString *url in @[@"https://www.example.com/a", @"https://example.com/a", @"http://a/b", @"https://a/b", @"https://evil.com/?www.example.com/", @""]) {
			BOOL matches = [[[FxGripURLWhitelist alloc] initWithPatterns:@[pattern]] matchesURLString:url];
			printf("url %s %s\t%s\n", pattern.UTF8String, url.UTF8String, matches ? "yes" : "no");
		}
	}
}

int main(int argc, char **argv)
{
	@autoreleasepool {
		if (argc != 3) {
			return 2;
		}
		if (strcmp(argv[1], "vectors") == 0) {
			Vectors();
			return 0;
		}
		BOOL writes = strcmp(argv[1], "write") == 0;
		NSString *folder = @(argv[2]);
		NSArray *codecs = @[@"lz4", @"zlib", @"lzma", @"lzfse"];
		FxGripCompression values[] = {FxGripCompressionLZ4, FxGripCompressionZlib, FxGripCompressionLZMA, FxGripCompressionLZFSE};
		for (NSUInteger i = 0; i < codecs.count; i++) {
			NSString *payload = [@"payload." stringByAppendingString:codecs[i]];
			NSString *envelope = [NSString stringWithFormat:@"envelope-%@.fxgz", codecs[i]];
			NSString *payloadPath = [folder stringByAppendingPathComponent:payload];
			NSString *envelopePath = [folder stringByAppendingPathComponent:envelope];
			if (writes) {
				if (![FxGripCompressedData(TestPicture(), values[i]) writeToFile:payloadPath atomically:YES] ||
					![FxGripEnvelopeCompressedData(TestBlob(), values[i], 0) writeToFile:envelopePath atomically:YES]) {
					return 1;
				}
				continue;
			}
			NSData *data = [NSData dataWithContentsOfFile:payloadPath];
			if (data != nil) {
				printf("%s\t%s\n", payload.UTF8String, [FxGripDecompressedData(data, values[i], 64 * 32 * 4) isEqual:TestPicture()] ? "same" : "refused");
			}
			data = [NSData dataWithContentsOfFile:envelopePath];
			if (data != nil) {
				printf("%s\t%s\n", envelope.UTF8String, [FxGripEnvelopeDecompressedData(data, NULL) isEqual:TestBlob()] ? "same" : "refused");
			}
		}
		NSURL *file = [NSURL fileURLWithPath:[folder stringByAppendingPathComponent:@"warm.fxpreset"]];
		NSString *photo = [folder stringByAppendingPathComponent:@"payload.jpeg"];
		if (writes) {
			return [TestPhoto().compressedData writeToFile:photo atomically:YES] && [TestPreset() savePresetToURL:file] ? 0 : 1;
		}
		NSData *payload = [NSData dataWithContentsOfFile:photo];
		if (payload != nil) {
			printf("payload.jpeg\t%s\n", FoundInPhoto(payload));
		}
		FxGripPreset *read = [FxGripPreset loadPresetFromURL:file];
		if (read != nil) {
			NSDictionary *found = read.presetDictionary, *expected = TestPreset().presetDictionary;
			NSMutableArray *other = [NSMutableArray array];
			for (NSString *key in [expected.allKeys sortedArrayUsingSelector:@selector(compare:)]) {
				if (![found[key] isEqual:expected[key]]) {
					[other addObject:key];
				}
			}
			printf("warm.fxpreset\t%s\n", other.count == 0 ? "same" : [@"other values: " stringByAppendingString:[other componentsJoinedByString:@", "]].UTF8String);
		}
	}
	return 0;
}
