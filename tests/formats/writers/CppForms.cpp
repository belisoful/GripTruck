// SPDX-License-Identifier: MIT
// Copyright © 2026 Belisoful
// Writes one file of each stored form with a C++ host library, and reads such files.
//
//   CppForms write <folder>   Writes every form.
//   CppForms read <folder>    Reads the files of any library, and prints one line for each: `<file>` and what it found.
//   CppForms vectors -        Prints the results of the functions that the libraries share, one line for each input.
//
// make-files.py replaces `griplib` with the library's name and compiles one program for each library. The
// values here are the values of FxGripForms.m.
#include <griplib/adapters/fxgrip/Preset.hpp>
#include <griplib/core/Codec.hpp>
#include <griplib/core/ColorGamut.hpp>
#include <griplib/core/CompressedImage.hpp>
#include <griplib/core/Curve.hpp>
#include <griplib/core/FlatType.hpp>
#include <griplib/core/Fmm.hpp>
#include <griplib/core/FrameData.hpp>
#include <griplib/core/Gradient.hpp>
#include <griplib/core/Histogram.hpp>
#include <griplib/core/InferenceDiskCache.hpp>
#include <griplib/core/LicensingSeam.hpp>
#include <griplib/core/ObjectTrackerData.hpp>
#include <griplib/core/ParticleInteraction.hpp>
#include <griplib/core/Path.hpp>
#include <griplib/core/Scene.hpp>
#include <griplib/core/SimulationStore.hpp>
#include <griplib/core/SpaceMotion.hpp>
#include <griplib/core/Timecode.hpp>
#include <griplib/core/UrlWhitelist.hpp>
#include <griplib/core/ValueDictionary.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

using namespace griplib;
namespace fs = std::filesystem;

namespace {

Bytes load(const fs::path& path)
{
	std::ifstream in(path, std::ios::binary);
	return Bytes(std::istreambuf_iterator<char>(in), {});
}

void save(const fs::path& path, std::span<const std::uint8_t> bytes)
{
	std::ofstream out(path, std::ios::binary | std::ios::trunc);
	out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

/*! A form: the file's name, its bytes, and what reading gives, "same" for the values of this program. */
struct Form {
	std::string name;
	std::function<Bytes()> write;
	std::function<std::string(const Bytes&)> read;
};

template <typename T>
Form form(std::string name, T value)
{
	return {std::move(name), [value] { return value.encode(); }, [value](const Bytes& bytes) {
		T out;
		if (Error e = T::decode(bytes, out)) {
			return "refused: " + e.describe();
		}
		return std::string(out == value ? "same" : "other values");
	}};
}

/*! 64 by 32 pixels of RGBA that every codec makes smaller: steps of 8 columns and 8 rows. */
ImageBuffer picture(BitDepth depth = BitDepth::UInt8)
{
	ImageDesc desc;
	desc.bounds = desc.regionOfDefinition = {0, 0, 64, 32};
	desc.depth = depth;
	ImageBuffer image(desc);
	for (std::size_t i = 0; i < image.bytes().size(); ++i) {
		const std::size_t pixel = i / 4, channel = i % 4, column = pixel % 64 / 8, row = pixel / 64 / 8;
		image.bytes()[i] = static_cast<std::uint8_t>(channel == 0 ? column : channel == 1 ? row : channel == 2 ? 64 : 255);
	}
	return image;
}

/*! 8192 bytes that compress: the low byte of i / 16. */
Bytes blob()
{
	Bytes bytes(8192);
	for (std::size_t i = 0; i < bytes.size(); ++i) {
		bytes[i] = static_cast<std::uint8_t>(i / 16);
	}
	return bytes;
}

struct Flat {
	static constexpr std::uint16_t kVersion = 3;
	double amount{0.25};
	std::string label{"flat"};
	void encode(ByteWriter& w) const
	{
		w.f64(amount);
		w.str(label);
	}
	static bool decode(ByteReader& r, std::uint16_t version, Flat& out) { return version == 3 && r.f64(out.amount) && r.str(out.label); }
	bool operator==(const Flat&) const = default;
};

FrameData frames(bool wide)
{
	FrameData data;
	data.frameDuration = 1.0 / 25.0;
	data.instanceUuid = "0F6E1C1A-5C3B-4E0B-9B53-2D1D4B7C9A10";
	data.header["name"] = Value("bake");
	data.header["steps"] = Value(12);
	data.set(-3, Bytes{1, 2, 3});
	data.set(0, Bytes{});
	data.set(41, Bytes{0xFF});
	if (wide) {
		data.set(static_cast<long>(3000000000LL), Bytes{9});
	}
	return data;
}

Form frameForm(std::string name, bool wide)
{
	return {std::move(name), [wide] { return frames(wide).encode(); }, [wide](const Bytes& bytes) {
		FrameData out;
		if (Error e = FrameData::decode(bytes, {}, out)) {
			return "refused: " + e.describe();
		}
		const FrameData expected = frames(wide);
		bool same = out.frameDuration == expected.frameDuration && out.instanceUuid == expected.instanceUuid && out.header == expected.header && out.frames() == expected.frames();
		for (long frame : expected.frames()) {
			same = same && out.at(frame) == expected.at(frame);
		}
		return std::string(same ? "same" : "other values");
	}};
}

Form imageForm(std::string name, Compression compression, BitDepth depth = BitDepth::UInt8)
{
	return {std::move(name), [=] { return CompressedImage::make(picture(depth).view(), compression).value().encode(); }, [=](const Bytes& bytes) {
		const std::optional<CompressedImage> image = CompressedImage::decode(bytes);
		if (!image) {
			return std::string("refused");
		}
		const std::optional<Bytes> pixels = image->pixels();
		const ImageBuffer expected = picture(depth);
		const std::span<const std::uint8_t> packed = expected.bytes();
		return std::string(image->compression() == compression && image->depth() == depth && pixels && std::equal(pixels->begin(), pixels->end(), packed.begin(), packed.end()) ? "same" : "other values");
	}};
}

/*! What a codec makes of the picture, without a container. FxGrip's codecs give and take the same. */
Form payloadForm(std::string name, Compression compression)
{
	const ImageGeometry geometry{64, 32, BitDepth::UInt8, Components::RGBA};
	return {std::move(name), [=] {
		const CompressedImage image = CompressedImage::make(picture().view(), compression).value();
		if (image.compression() != compression) {
			throw std::runtime_error("the codec did not make the picture smaller");
		}
		return Bytes(image.payload().begin(), image.payload().end());
	}, [=](const Bytes& bytes) {
		const std::optional<Bytes> pixels = ImageCodecs::find(compression)->decode(geometry, bytes);
		if (!pixels) {
			return std::string("refused");
		}
		const ImageBuffer expected = picture();
		int largest = pixels->size() == expected.bytes().size() ? 0 : 255;
		for (std::size_t i = 0; largest < 255 && i < pixels->size(); ++i) {
			largest = std::max(largest, std::abs(static_cast<int>((*pixels)[i]) - static_cast<int>(expected.bytes()[i])));
		}
		return std::string(largest == 0 ? "same" : largest <= 8 && compression == Compression::JPEG ? "close" : "other values");
	}};
}

Form envelopeForm(std::string name, Compression compression)
{
	return {std::move(name), [=] { return envelopeCompress(blob(), compression); }, [](const Bytes& bytes) {
		Bytes out;
		if (Error e = envelopeDecompress(bytes, out)) {
			return "refused: " + e.describe();
		}
		return std::string(out == blob() ? "same" : "other values");
	}};
}

fxgrip::Preset preset()
{
	fxgrip::Preset p;
	p.createdBy = 7;
	p.values = {{1, Value(0.5)}, {2, Value(3)}, {3, Value(true)}, {4, Value("Größe & <Text>")}};
	p.tags = {{1, {"look", "size"}}};
	p.meta = {{1, {{"note", Value("kept")}}}};
	p.framework = "GripTruckTest";
	p.uuid = "6B0B2F0E-6D0A-4F0C-8E57-0C3C5A1B2D3E";
	p.name = "Warm";
	p.tag = "look";
	p.createdTime = "2026-12-29T12:00:00Z";
	p.pluginAuthor = "Author";
	p.pluginLocalizedName = "Plug-in";
	p.pluginUuid = "A0E3C6B4-9D6D-4C7E-8C39-5B1F1F6F2A11";
	p.pluginVersion = "1.2";
	p.productId = "com.example.product";
	// AEGrip's preset has no place for these three.
#ifdef GRIP_HAS_PRESET_MEDIA
	p.category = "Looks";
	p.thumbnail = "warm.png";
	p.preview = "warm.mov";
#endif
	return p;
}

InferenceImage cached(const fs::path& folder, const Bytes* replace, Bytes* written)
{
	fs::remove_all(folder);
	InferenceDiskCache cache(folder);
	const ImageBuffer image = picture();
	const std::string key = InferenceDiskCache::key("griptruck-test", image.view());
	if (Error e = cache.store(key, image.view())) {
		std::cerr << e.describe() << "\n";
	}
	for (const fs::directory_entry& entry : fs::directory_iterator(folder)) {
		if (written != nullptr) {
			*written = load(entry.path());
		}
		if (replace != nullptr) {
			save(entry.path(), *replace);
		}
	}
	InferenceDiskCache again(folder);
	return again.find(key);
}

std::vector<Form> forms()
{
	std::vector<Form> out;
	CurveSet curves;
	const std::vector<Point2D> bend{{0, 0}, {0.25, 0.4}, {1, 1}};
	const std::vector<Point2D> hue{{0.1, 0.5}, {0.6, 0.75}};
	curves.setCurve("luma", CurveData(bend, CurveRole::Remap, CurveDomain::Linear));
	curves.setCurve("hue", CurveData(hue, CurveRole::Shift, CurveDomain::Circular));
	out.push_back(form("curves.ogcs", curves));

	out.push_back(form("gradient.oggr", GradientData({{0, {0, 0, 0, 1}, 0.5}, {0.4, {1, 0.5, 0.25, 0.75}, 0.3}, {1, {1, 1, 1, 0}, 0.5}})));

	HistogramLevels levels;
	levels.channel(HistogramChannel::RGB) = {0.1, 0.05, 0.9, 0.95, 1.4};
	levels.channel(HistogramChannel::Blue).gamma = 0.8;
	out.push_back(form("levels.oghl", levels));

	const std::vector<PathVertex> vertices{{{0.1, 0.2}, {0, 0}, {0.1, 0}, 0, PathStyle::Bezier}, {{0.8, 0.3}, {-0.1, 0}, {0, 0}, 0.5, PathStyle::XSpline}, {{0.5, 0.9}, {}, {}, 0, PathStyle::Linear}};
	out.push_back(form("path.ogpd", PathData(vertices, true)));

	ValueDictionary dictionary;
	dictionary.set("bool", Value(true));
	dictionary.set("int", Value(-7));
	dictionary.set("double", Value(2.5));
	dictionary.set("point", Value(Point2D{1, 2}));
	dictionary.set("point3", Value(Point3D{1, 2, 3}));
	dictionary.set("rgb", Value(RGB{0.1, 0.2, 0.3}));
	dictionary.set("rgba", Value(RGBA{0.1, 0.2, 0.3, 0.4}));
	dictionary.set("text", Value("Größe"));
	dictionary.set("bytes", Value(Bytes{0, 255}));
	dictionary.set("empty", Value());
	dictionary.set("tree", ValueNode::Map{{"list", ValueNode::Array{Value(1), Value("two")}}});
	dictionary.setExemptPaths({"tree.list"});
	dictionary.setLocked(true);
	out.push_back(form("dictionary.ogvd", dictionary));

	out.push_back(form("whitelist.oguw", UrlWhitelist{"https://*.example.com/*", "http://localhost/*"}));

	ParticleInteraction interaction;
	interaction.enabled = true;
	interaction.kind = InteractionKind::Gravity | InteractionKind::Magnetic;
	interaction.gravityStrength = 2;
	interaction.softening = 0.02;
	interaction.accuracy = InteractionAccuracy::Fine;
	out.push_back(form("interaction.ogpi", interaction));

	ObjectTrackerData tracker;
	tracker.label = "Face";
	tracker.shape = TrackerShape::Quadrilateral;
	tracker.resolution = TrackerResolution::Half;
	tracker.smoothing = 3;
	tracker.includeLeadingFilters = true;
	tracker.centerParameter = 12;
	tracker.anchorParameters = {13, 14};
	tracker.setSample(-1, {{0.1, 0.2, 0.3, 0.4}, 0.5, 0.75f});
	tracker.setSample(10, {{0.2, 0.2, 0.4, 0.4}, 0, 1.0f});
	out.push_back(form("tracker.ogot", tracker));

	SceneSnapshot scene;
	scene.camera.cameraToWorld = Float4x4::translation({1, 2, 3});
	scene.camera.focalLength = 35;
	scene.nextCamera = Float4x4::translation({1, 2, 4});
	scene.lights.push_back({LightKind::Spot, {1, 0.5, 0.25}, 2, {0, 5, 0}, {0, -1, 0}, 30, 10});
	out.push_back(form("scene.ogsc", scene));

	LicenseEntitlement entitlement;
	entitlement.productId = "com.example.product";
	entitlement.providerName = "file";
	entitlement.status = LicenseStatus::Licensed;
	entitlement.kind = LicenseKind::Subscription;
	entitlement.issuedAt = 1767000000;
	entitlement.expiresAt = 1798536000;
	entitlement.willRenew = true;
	entitlement.activationId = "activation";
	out.push_back(form("entitlement.ogle", entitlement));
	out.push_back({"entitlement.json", [entitlement] {
		const std::string text = entitlement.toJson();
		return Bytes(text.begin(), text.end());
	}, [entitlement](const Bytes& bytes) {
		LicenseEntitlement e;
		if (Error error = LicenseEntitlement::fromJson(std::string(bytes.begin(), bytes.end()), e)) {
			return "refused: " + error.describe();
		}
		return std::string(e == entitlement ? "same" : "other values");
	}});

	const BodyTransforms bodies{{"ball", Float4x4::translation({0, 1, 0})}, {"box", Float4x4::identity()}};
	out.push_back({"bodies.ogbt", [bodies] { return encodeBodyTransforms(bodies); }, [bodies](const Bytes& bytes) {
		BodyTransforms read;
		if (Error e = decodeBodyTransforms(bytes, read)) {
			return "refused: " + e.describe();
		}
		return std::string(read == bodies ? "same" : "other values");
	}});

	out.push_back({"flat.gflt", [] { return FlatTypeOf<Flat>().flatten(std::make_shared<Flat>().get()); }, [](const Bytes& bytes) {
		std::uint16_t version = 0;
		const auto read = FlatTypeOf<Flat>().unflatten(bytes, &version);
		return std::string(read.ok() && version == 3 && *static_cast<const Flat*>(read.value().get()) == Flat{} ? "same" : "refused");
	}});

	out.push_back(frameForm("frames.ogfd", false));
	out.push_back(frameForm("frames-wide.ogfd", true));

	const std::pair<const char*, Compression> codecs[] = {{"lz4", Compression::LZ4}, {"zlib", Compression::Zlib}, {"lzma", Compression::LZMA}, {"lzfse", Compression::LZFSE}};
	out.push_back(imageForm("image-none.ogci", Compression::None));
	for (const auto& [name, compression] : codecs) {
		out.push_back(imageForm(std::string("image-") + name + ".ogci", compression));
		out.push_back(payloadForm(std::string("payload.") + name, compression));
		out.push_back(envelopeForm(std::string("envelope-") + name + ".ogz1", compression));
	}
	out.push_back(payloadForm("payload.jpeg", Compression::JPEG));
#ifdef GRIP_HAS_UINT15
	out.push_back(imageForm("image-uint15.ogci", Compression::None, BitDepth::UInt15));
#endif

	out.push_back({"picture.ogic", [] {
		Bytes written;
		cached(fs::path(GRIP_WORK) / "cache", nullptr, &written);
		return written;
	}, [](const Bytes& bytes) {
		const InferenceImage image = cached(fs::path(GRIP_WORK) / "cache", &bytes, nullptr);
		if (!image) {
			return std::string("refused");
		}
		const ImageBuffer expected = picture();
		return std::string(std::equal(expected.bytes().begin(), expected.bytes().end(), image->bytes().begin(), image->bytes().end()) ? "same" : "other values");
	}});

	out.push_back({"warm.fxpreset", [] {
		const std::string text = preset().serialize();
		return Bytes(text.begin(), text.end());
	}, [](const Bytes& bytes) {
		fxgrip::Preset read;
		if (Error e = fxgrip::Preset::parse(std::string(bytes.begin(), bytes.end()), read)) {
			return "refused: " + e.describe();
		}
		// Both C++ libraries write a Boolean value of a parameter as the integer 1, so the texts are compared.
		return std::string(read.serialize() == preset().serialize() ? "same" : "other values");
	}});
	return out;
}

template <typename Range>
void print(const std::string& name, const Range& numbers)
{
	std::cout << name;
	for (double number : numbers) {
		std::cout << "\t" << number;
	}
	std::cout << "\n";
}

void vectors()
{
	std::cout << std::setprecision(9);
	const std::vector<std::pair<std::string, std::vector<CurvePoint>>> curves = {
		{"bend", {{0, 0}, {0.25f, 0.4f}, {1, 1}}}, {"steep", {{0.2f, 0.1f}, {0.3f, 0.9f}, {0.8f, 0.2f}}}, {"point", {{0.5f, 0.7f}}}, {"none", {}}};
	for (const auto& [name, points] : curves) {
		std::vector<float> lut(17);
		buildCurveLut(points, lut);
		print("curve " + name, lut);
		buildCurveLutPeriodic(points, lut);
		print("periodic curve " + name, lut);
	}
	for (int rate = 0; rate < 12; ++rate) {
		const FrameRate frameRate = frameRateFor(static_cast<StandardFrameRate>(rate));
		for (bool drop : {false, true}) {
			for (std::int64_t frame : {0, 1, 1799, 1800, 17981, 17982, 107892, 5000000, -1}) {
				std::cout << "timecode " << standardFrameRateNames()[static_cast<std::size_t>(rate)] << (drop ? " drop " : " ") << frame << "\t" << timecodeString(frame, frameRate, drop) << "\n";
			}
		}
	}
	for (std::uint32_t index : {0u, 1u, 1000u, 4294967295u}) {
		const Float3 three = particleRand3(index, 7, 2);
		print("random " + std::to_string(index), std::array{particleRand(index, 7, 1), three.x, three.y, three.z});
	}
	for (double angle : {0.0, 0.5, 2.0, 4.0}) {
		std::ostringstream name;
		name << angle;
		print("spread " + name.str(), std::array{particleSpreadTangent(angle)});
	}
	const auto turned = [](float angle, Float3 at) {
		Float4x4 m;
		m.columns[0] = {std::cos(angle), 0, -std::sin(angle), 0};
		m.columns[1] = {0, 1, 0, 0};
		m.columns[2] = {std::sin(angle), 0, std::cos(angle), 0};
		m.columns[3] = {at.x, at.y, at.z, 1};
		return m;
	};
	const Float4x4 before = turned(0.1f, {0, 1, 5}), after = turned(0.35f, {0.5f, 1.25f, 4});
	const auto printMotion = [](const std::string& name, const CameraMotion& m) {
		print("motion " + name, std::array{m.linearVelocity.x, m.linearVelocity.y, m.linearVelocity.z, m.angularVelocity.x, m.angularVelocity.y, m.angularVelocity.z});
	};
	printMotion("central", cameraMotionCentral(before, after, 0.04f));
	printMotion("forward", cameraMotionForward(before, after, 0.04f));
	printMotion("backward", cameraMotionBackward(before, after, 0.04f));
	// Enough points for the expansion, not only the direct sum.
	constexpr std::uint32_t count = 6000;
	std::array<std::vector<float>, 4> points;
	for (std::uint32_t i = 0; i < count; ++i) {
		const Float3 at = particleRand3(i, 3, 0);
		points[0].push_back(at.x);
		points[1].push_back(at.y);
		points[2].push_back(at.z);
		points[3].push_back(1.0f / count);
	}
	std::array<std::vector<float>, 3> field{std::vector<float>(count), std::vector<float>(count), std::vector<float>(count)};
	FmmWorkspace workspace;
	const auto printField = [&](const std::string& name) {
		for (std::uint32_t i : {0u, 2999u, 5999u}) {
			print("field " + name + " " + std::to_string(i), std::array{field[0][i], field[1][i], field[2][i]});
		}
	};
	fmmEvaluateField(workspace, FmmParameters{}, points[0], points[1], points[2], points[3], field[0], field[1], field[2]);
	printField("multipole");
	fmmEvaluateFieldDirect(1e-3f, points[0], points[1], points[2], points[3], field[0], field[1], field[2]);
	printField("direct");
	const std::pair<const char*, ColorPrimaries> spaces[] = {{"709", ColorPrimaries::Rec709}, {"2020", ColorPrimaries::Rec2020}};
	for (const auto& [from, source] : spaces) {
		print(std::string("luminance ") + from, luminanceWeights(source));
		print(std::string("to XYZ ") + from, rgbToXyzMatrix(source).m);
		print(std::string("from XYZ ") + from, xyzToRgbMatrix(source).m);
		for (const auto& [to, target] : spaces) {
			print(std::string("gamut ") + from + " to " + to, gamutConversionMatrix(source, target).m);
		}
	}
	for (double value : {0.0, 0.002, 0.04045, 0.18, 0.5, 1.0, 2.0, -0.1}) {
		std::ostringstream name;
		name << value;
		print("sRGB to linear " + name.str(), std::array{toLinear(ColorTransfer::Srgb, value)});
		print("linear to sRGB " + name.str(), std::array{fromLinear(ColorTransfer::Srgb, value)});
	}
	for (const char* pattern : {"*", "https://*.example.com/*", "example.com", "*.example.com", "http?://a/*", "https://EXAMPLE.com/a"}) {
		for (const char* url : {"https://www.example.com/a", "https://example.com/a", "http://a/b", "https://a/b", "https://evil.com/?www.example.com/", ""}) {
			std::cout << "url " << pattern << " " << url << "\t" << (UrlWhitelist{pattern}.matches(url) ? "yes" : "no") << "\n";
		}
	}
	const GradientData gradient({{0, {0, 0, 0, 1}, 0.5}, {0.4, {1, 0.5, 0.25, 0.75}, 0.3}, {1, {1, 1, 1, 0}, 0.5}});
	HistogramLevels levels;
	levels.channel(HistogramChannel::RGB) = {0.1, 0.05, 0.9, 0.95, 1.4};
	levels.channel(HistogramChannel::Blue).gamma = 0.8;
	for (double at : {-0.5, 0.0, 0.1, 0.2, 0.4, 0.58, 0.7, 1.0, 1.5}) {
		std::ostringstream name;
		name << at;
		const RGBA color = gradient.colorAt(at);
		print("gradient " + name.str(), std::array{color.r, color.g, color.b, color.a});
		const RGBA level = levels.apply({at, at, at, at});
		print("levels " + name.str(), std::array{level.r, level.g, level.b, level.a});
	}
}

}  // namespace

int main(int argc, char** argv)
{
	if (argc != 3) {
		return 2;
	}
	if (std::string_view(argv[1]) == "vectors") {
		vectors();
		return 0;
	}
	const fs::path folder = argv[2];
	for (const Form& f : forms()) {
		if (std::string_view(argv[1]) == "write") {
			save(folder / f.name, f.write());
		} else if (fs::exists(folder / f.name)) {
			std::string found = f.read(load(folder / f.name));
			std::replace(found.begin(), found.end(), '\n', ' ');
			std::cout << f.name << "\t" << found << "\n";
		}
	}
	return 0;
}
