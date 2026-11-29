#pragma once

#include <string_view>

struct BlockObject
{
    int xPosition = 0;
    int yPosition = 0; // for pits, this holds their endX position
    int objectType = 0;
};

struct BackgroundChange
{
    int xPosition = 0;
    int colorID = 0;
};

struct GravityChange
{
    int xPosition = 0;
};

struct BlocksRiseTrigger
{
    int startXPosition = 0;
    int endXPosition = 0;
};

struct BlocksFallTrigger
{
    int startXPosition = 0;
    int endXPosition = 0;
};

struct GDSplitScreenObjectData
{
    std::string_view stringPrefix = "1,2924,2,";
    std::string_view stringMiddle = ",3,2970,155,1,36,1,175,1,176,1,191,1,179,1,189,";
    std::string_view stringRemainder = ",181,1,182,1,190,1,10,0.2,85,2;";
};

struct GDRisingBlocksData
{
    std::string_view stringPrefix = "1,";
    std::string_view stringMiddle = ",2,";
    std::string_view stringRemainder = ",3,2940,155,1,36,1,217,1";
};

struct GDFallingBlocksData
{
    std::string_view stringPrefix = "1,";
    std::string_view stringMiddle = ",2,";
    std::string_view stringRemainder = ",3,2910,155,1,36,1,217,2";
};
