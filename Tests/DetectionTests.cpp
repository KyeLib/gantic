#include "CppUnitTest.h"
#include "Detection.h"

#include <filesystem>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

using Samples = std::vector<TelemetrySample>;

//Samples are { timeMs, x, y, inputs, score }

TEST_CLASS(InputRateTests)
{
public:

    TEST_METHOD(NoSamplesIsClean)
    {
        Assert::IsTrue(detectInputRate({}, 20).empty());
    }

    TEST_METHOD(ExactlyAtLimitIsClean)
    {
        Assert::IsTrue(detectInputRate(Samples{ { 0, 0, 0, 20, 0 } }, 20).empty());
    }

    TEST_METHOD(OneOverLimitIsFlagged)
    {
        const auto violations{ detectInputRate(Samples{ { 0, 0, 0, 21, 0 } }, 20) };
        Assert::AreEqual(size_t{ 1 }, violations.size());
        Assert::AreEqual(21.0, violations[0].peak);
    }

    TEST_METHOD(InputsWithinOneSecondAddUp)
    {
        Assert::AreEqual(size_t{ 1 }, detectInputRate(Samples{ { 0, 0, 0, 15, 0 }, { 999, 0, 0, 15, 0 } }, 20).size());
    }

    TEST_METHOD(InputsOneSecondApartDoNotAddUp)
    {
        Assert::IsTrue(detectInputRate(Samples{ { 0, 0, 0, 15, 0 }, { 1000, 0, 0, 15, 0 } }, 20).empty());
    }
};

TEST_CLASS(MovementTests)
{
public:

    TEST_METHOD(OneSampleIsClean)
    {
        Assert::IsTrue(detectMovement(Samples{ { 0, 0, 0, 0, 0 } }, 10).empty());
    }

    TEST_METHOD(ExactlyAtLimitIsClean)
    {
        Assert::IsTrue(detectMovement(Samples{ { 0, 0, 0, 0, 0 }, { 1000, 10, 0, 0, 0 } }, 10).empty());
    }

    TEST_METHOD(OverLimitIsFlagged)
    {
        Assert::AreEqual(size_t{ 1 }, detectMovement(Samples{ { 0, 0, 0, 0, 0 }, { 1000, 10.1, 0, 0, 0 } }, 10).size());
    }

    TEST_METHOD(DiagonalMovementUsesBothAxes)
    {
        //8 m on each axis is about 11.3 m in total
        Assert::AreEqual(size_t{ 1 }, detectMovement(Samples{ { 0, 0, 0, 0, 0 }, { 1000, 8, 8, 0, 0 } }, 10).size());
    }

    TEST_METHOD(TeleportInSameMillisecondIsFlagged)
    {
        Assert::AreEqual(size_t{ 1 }, detectMovement(Samples{ { 5, 0, 0, 0, 0 }, { 5, 500, 0, 0, 0 } }, 10).size());
    }

    TEST_METHOD(ContinuousSpeedingIsOneViolation)
    {
        const auto violations{ detectMovement(Samples{
            { 0, 0, 0, 0, 0 }, { 100, 5, 0, 0, 0 }, { 200, 15, 0, 0, 0 }, { 300, 20, 0, 0, 0 } }, 10) };

        Assert::AreEqual(size_t{ 1 }, violations.size());
        Assert::AreEqual(0LL, violations[0].startMs);
        Assert::AreEqual(300LL, violations[0].endMs);
        Assert::AreEqual(100.0, violations[0].peak, 0.001);
    }

    TEST_METHOD(SeparateBurstsAreSeparateViolations)
    {
        Assert::AreEqual(size_t{ 2 }, detectMovement(Samples{
            { 0, 0, 0, 0, 0 }, { 100, 50, 0, 0, 0 }, { 200, 50, 0, 0, 0 }, { 300, 0, 0, 0, 0 } }, 10).size());
    }
};

TEST_CLASS(ScoreGainTests)
{
public:

    TEST_METHOD(HighStartingScoreIsClean)
    {
        Assert::IsTrue(detectScoreGain(Samples{ { 0, 0, 0, 0, 99999 } }, 500).empty());
    }

    TEST_METHOD(ExactlyAtLimitIsClean)
    {
        Assert::IsTrue(detectScoreGain(Samples{ { 0, 0, 0, 0, 0 }, { 100, 0, 0, 0, 500 } }, 500).empty());
    }

    TEST_METHOD(OverLimitIsFlagged)
    {
        Assert::AreEqual(size_t{ 1 }, detectScoreGain(Samples{ { 0, 0, 0, 0, 0 }, { 100, 0, 0, 0, 501 } }, 500).size());
    }

    TEST_METHOD(GainIsAveragedOverRecordingGap)
    {
        Assert::IsTrue(detectScoreGain(Samples{ { 0, 0, 0, 0, 0 }, { 10000, 0, 0, 0, 4000 } }, 500).empty());
        Assert::AreEqual(size_t{ 1 }, detectScoreGain(Samples{ { 0, 0, 0, 0, 0 }, { 10000, 0, 0, 0, 6000 } }, 500).size());
    }
};

TEST_CLASS(SampleDataTests)
{
public:

    TEST_METHOD(EachCheaterIsCaughtAndNormalPlayerIsClean)
    {
        const auto path{ std::filesystem::path{ __FILE__ }.parent_path().parent_path() / "GameplayMonitor" / "SampleTelemetry.csv" };
        const PlayerTelemetry players{ loadTelemetry(path.string()) };
        const DetectionLimits limits;

        Assert::AreEqual(size_t{ 4 }, players.size());

        for (const auto& [player, samples] : players)
        {
            Assert::AreEqual(player == "auto_clicker", !detectInputRate(samples, limits.maxInputsPerSecond).empty());
            Assert::AreEqual(player == "speed_hacker", !detectMovement(samples, limits.maxSpeed).empty());
            Assert::AreEqual(player == "score_hacker", !detectScoreGain(samples, limits.maxScorePerSecond).empty());
        }

        Assert::AreEqual(3, analyzePlayers(players, limits));
    }
};
