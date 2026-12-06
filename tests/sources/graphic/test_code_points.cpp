#include "graphic/test_code_points.hpp"

#include <stdexcept>

#include "utility/graphic/text/code_points.hpp"

using namespace utility::graphic;
using namespace tests::utility::graphic;

TEST_F(TestCodePoints, ParseAndLookup)
{
	CodePoints codes("space 0x20\nA 0x41\neuro 20ac\n");
	EXPECT_EQ(codes.getCode("space"), 0x20);
	EXPECT_EQ(codes.getCode("A"), 0x41);
	EXPECT_EQ(codes.getCode("euro"), 0x20AC);
}

TEST_F(TestCodePoints, MissingNameReturnsZero)
{
	CodePoints codes("A 41\n");
	EXPECT_EQ(codes.getCode("missing"), 0);
}

TEST_F(TestCodePoints, EmptyContentYieldsNoCodes)
{
	CodePoints codes("");
	EXPECT_EQ(codes.getCode("A"), 0);
}

TEST_F(TestCodePoints, ToUtf8Ascii)
{
	EXPECT_EQ(CodePoints::toUtf8(0x41), std::string("A"));
}

TEST_F(TestCodePoints, ToUtf8TwoByte)
{
	EXPECT_EQ(CodePoints::toUtf8(0xE9), std::string("\xC3\xA9"));
}

TEST_F(TestCodePoints, ToUtf8ThreeByte)
{
	EXPECT_EQ(CodePoints::toUtf8(0x20AC), std::string("\xE2\x82\xAC"));
}

TEST_F(TestCodePoints, ToUtf8FourByte)
{
	EXPECT_EQ(CodePoints::toUtf8(0x1F600), std::string("\xF0\x9F\x98\x80"));
}

TEST_F(TestCodePoints, ToUtf8AcceptsBoundaryScalarValues)
{
	EXPECT_EQ(CodePoints::toUtf8(0xD7FF), std::string("\xED\x9F\xBF"));
	EXPECT_EQ(CodePoints::toUtf8(0xE000), std::string("\xEE\x80\x80"));
	EXPECT_EQ(CodePoints::toUtf8(0x10FFFF), std::string("\xF4\x8F\xBF\xBF"));
}

TEST_F(TestCodePoints, ToUtf8RejectsSurrogates)
{
	EXPECT_THROW(static_cast<void>(CodePoints::toUtf8(0xD800)),
				 std::invalid_argument);
	EXPECT_THROW(static_cast<void>(CodePoints::toUtf8(0xDBFF)),
				 std::invalid_argument);
	EXPECT_THROW(static_cast<void>(CodePoints::toUtf8(0xDC00)),
				 std::invalid_argument);
	EXPECT_THROW(static_cast<void>(CodePoints::toUtf8(0xDFFF)),
				 std::invalid_argument);
}

TEST_F(TestCodePoints, ToUtf8RejectsValuesAboveMaxScalar)
{
	EXPECT_THROW(static_cast<void>(CodePoints::toUtf8(0x110000)),
				 std::invalid_argument);
	EXPECT_THROW(static_cast<void>(CodePoints::toUtf8(0xFFFFFFFF)),
				 std::invalid_argument);
}

TEST_F(TestCodePoints, MalformedLinesAreSkipped)
{
	CodePoints codes("blank \nword xyz\nhuge 10000000000000000\nA 41\n");
	EXPECT_EQ(codes.getCode("blank"), 0);
	EXPECT_EQ(codes.getCode("word"), 0);
	EXPECT_EQ(codes.getCode("huge"), 0);
	EXPECT_EQ(codes.getCode("A"), 0x41);
}

TEST_F(TestCodePoints, CodeAbove32BitsIsNotTruncated)
{
	CodePoints codes("wrapped 100000041\n");
	EXPECT_EQ(codes.getCode("wrapped"), 0);
}

TEST_F(TestCodePoints, CarriageReturnAndExtraSpacesAreAccepted)
{
	CodePoints codes("home  e88a\r\n");
	EXPECT_EQ(codes.getCode("home"), 0xe88a);
}
