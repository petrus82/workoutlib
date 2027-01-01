#include <gtest/gtest.h>

import std;
import workoutlib;
import fitmodule;
import textfiles;
import trainingdatawriter;

using namespace std::chrono_literals;

// Minimal FIT activity file, decodable but of file type Activity instead
// of Workout. Duplicated verbatim from testing/file_tests.cpp (module test
// units cannot reference each other's file scope symbols).
static constexpr std::array ActivityFitContent{
  0x0e, 0x20, 0x48, 0x08, 0x8c, 0x00, 0x00, 0x00, 0x2e, 0x46, 0x49, 0x54, 0x70,
  0x4e, 0x40, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x01, 0x00, 0x01, 0x02, 0x04,
  0x04, 0x04, 0x06, 0x00, 0x04, 0xff, 0x00, 0x00, 0xb6, 0xf5, 0x44, 0x41, 0x00,
  0x00, 0x12, 0x00, 0x04, 0xfd, 0x04, 0x06, 0x02, 0x04, 0x06, 0x07, 0x04, 0x06,
  0x08, 0x04, 0x06, 0x01, 0x00, 0xb6, 0xf5, 0x44, 0x00, 0xb6, 0xf5, 0x44, 0xe8,
  0x03, 0x00, 0x00, 0xe8, 0x03, 0x00, 0x00, 0x42, 0x00, 0x00, 0x13, 0x00, 0x04,
  0xfd, 0x04, 0x06, 0x02, 0x04, 0x06, 0x07, 0x04, 0x06, 0x08, 0x04, 0x06, 0x02,
  0x00, 0xb6, 0xf5, 0x44, 0x00, 0xb6, 0xf5, 0x44, 0xe8, 0x03, 0x00, 0x00, 0xe8,
  0x03, 0x00, 0x00, 0x43, 0x00, 0x00, 0x14, 0x00, 0x02, 0xfd, 0x04, 0x06, 0x05,
  0x04, 0x06, 0x03, 0x00, 0xb6, 0xf5, 0x44, 0x00, 0x00, 0x00, 0x00, 0x44, 0x00,
  0x00, 0x22, 0x00, 0x03, 0xfd, 0x04, 0x06, 0x05, 0x04, 0x06, 0x02, 0x02, 0x04,
  0x04, 0x00, 0xb6, 0xf5, 0x44, 0x00, 0xb6, 0xf5, 0x44, 0x01, 0x00, 0xea, 0x43,
};

// Text file contents missing the file specific header start token.
static constexpr std::string_view missingHeader{
  "This file is missing its header section.\n"
};

namespace Workouts
{
static constexpr uint16_t ftp{ 300 };

// ============================================================================
// Test Fixture: WorkoutIntegrationTest
// ============================================================================

/**
 * @brief Integration test fixture for the Workout class.
 *
 * This fixture provides:
 * - Embedded ERG, MRC, and Plan file content for testing
 * - Helper functions to create temporary files from string content
 * - FTP and intensity constants used across all tests
 */
class WorkoutIntegrationTest : public ::testing::Test
{
protected:
  // FTP and intensity constants
  static constexpr uint16_t powerLow{ 150 };  // 50% FTP
  static constexpr uint16_t relLow{ 50 };     // 50% FTP
  static constexpr uint16_t powerHigh{ 300 }; // 100% FTP
  static constexpr uint16_t relHigh{ 100 };   // 100% FTP
  static constexpr uint16_t repeats{ 2 };

  static constexpr std::chrono::seconds warmupDuration{ 600 };   // 10 minutes
  static constexpr std::chrono::minutes warmupMin{ 10 };         // 10 minutes
  static constexpr std::chrono::seconds intervalDuration{ 300 }; // 5 minutes
  static constexpr std::chrono::minutes intervalMin{ 5 };        // 5 minutes
  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  std::string_view workoutName{ "Workout Name" };
  static constexpr std::string_view workoutNotes{
    "This is a longer Note with longer lines which have no meaning but some\n"
    "linebreaks and a bunch of crazy characters like these:\n"
    "ÄÖÜäöüß!?.,;:@|<>"
  };
  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  const std::string ergFileContent{
    std::format (
        "[COURSE HEADER]\n"
        "FILE NAME = {}\n"
        "DESCRIPTION = This is a longer Note with longer lines which have no "
        "meaning but some\n"
        "DESCRIPTION = linebreaks and a bunch of crazy characters like "
        "these:\n"
        "DESCRIPTION = ÄÖÜäöüß!?.,;:@|<>\n"
        "FTP = {}\n"
        "MINUTES WATTS\n"
        "[END COURSE HEADER]\n"
        "[COURSE DATA]\n"
        "{}\t{}\n"
        "{}\t{}\n"
        "{}\t{}\n"
        "{}\t{}\n"
        "[END COURSE DATA]\n",
        workoutName, std::to_string (ftp), 0, powerLow, warmupMin.count (),
        powerLow, warmupMin.count (), powerHigh,
        warmupMin.count () + intervalMin.count (), powerHigh),
  };

  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  const std::string mrcFileContent{
    std::format (
        "[COURSE HEADER]\n"
        "FILE NAME = {}\n"
        "DESCRIPTION = This is a longer Note with longer lines which have no "
        "meaning but some\n"
        "DESCRIPTION = linebreaks and a bunch of crazy characters like "
        "these:\n"
        "DESCRIPTION = ÄÖÜäöüß!?.,;:@|<>\n"
        "MINUTES PERCENT\n"
        "[END COURSE HEADER]\n"
        "[COURSE DATA]\n"
        "{}\t{}\n"
        "{}\t{}\n"
        "{}\t{}\n"
        "{}\t{}\n"
        "[END COURSE DATA]\n",
        workoutName, 0, relLow, warmupMin.count (), relLow, warmupMin.count (),
        relHigh, warmupMin.count () + intervalMin.count (), relHigh),
  };

  // ============================================================================
  // Embedded Plan File Content
  // ============================================================================
  // Plan files use =HEADER=/=STREAM=/=INTERVAL= markers:
  // - =HEADER= section contains NAME, DESCRIPTION, etc.
  // - =STREAM= separates header from intervals
  // - =INTERVAL= markers delimit individual intervals
  // - Each interval has key=value pairs:
  //   - MESG_DURATION_SEC>=X?EXIT: duration with exit condition
  //   - REPEAT=N: number of repetitions
  //   - PWR_LO/PWR_HI: power range (Watts)
  //   - PERCENT_FTP_LO/PERCENT_FTP_HI: power range (%FTP)
  //   - HR_LO/HR_HI: heart rate range (BPM)
  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  const std::string planFileContent{
    std::format (
        "=HEADER=\n"
        "NAME={}\n"
        "DURATION={}\n"
        "DESCRIPTION = This is a longer Note with longer lines which have no "
        "meaning but some\n"
        "DESCRIPTION = linebreaks and a bunch of crazy characters like "
        "these:\n"
        "DESCRIPTION = ÄÖÜäöüß!?.,;:@|<>\n"
        "WORKOUT_TYPE=0\n"
        "\n=STREAM=\n"
        "\n=INTERVAL=\n"
        "REPEAT={}\n"
        "\n=SUBINTERVAL=\n"
        "PWR_LO={}\n"
        "PWR_HI={}\n"
        "MESG_DURATION_SEC>={}?EXIT\n"
        "\n=SUBINTERVAL=\n"
        "PERCENT_FTP_LO={}\n"
        "PERCENT_FTP_HI={}\n"
        "MESG_DURATION_SEC>={}?EXIT\n",
        workoutName,
        std::to_string ((warmupDuration.count () + intervalDuration.count ())
                        * repeats),
        repeats, powerLow, powerHigh, warmupDuration.count (), relLow, relHigh,
        intervalDuration.count ()),
  };

  // Temporary file tracking
  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  std::vector<std::filesystem::path> m_tempFiles;

  // ============================================================================
  // Helper Functions
  // ============================================================================

  /**
   * @brief Create a temporary file with the given content and extension.
   * @param content The file content to write.
   * @param extension The file extension (e.g., ".fit", ".erg", ".mrc",
   * ".plan").
   * @return std::filesystem::path to the created temporary file.
   * @throws std::runtime_error if file creation fails.
   */
  std::filesystem::path createTempFile (std::string_view content,
                                        std::string_view extension)
  {
    std::string tempPath
        = std::format ("/tmp/workout_test_{}{}", std::rand (), extension);
    std::ofstream file (tempPath);
    if (!file.is_open ())
      {
        throw std::runtime_error (
            std::format ("Failed to create temporary file: {}", tempPath));
      }
    file << content;
    file.close ();
    m_tempFiles.push_back (tempPath);
    return tempPath;
  }

  /**
   * @brief Clean up all temporary files created during the test.
   */
  void TearDown () override
  {
    for (const auto &path : m_tempFiles)
      {
        if (std::filesystem::exists (path))
          {
            std::filesystem::remove (path);
          }
      }
    m_tempFiles.clear ();
  }

  /**
   * @brief Verify that an expected result is valid and return the value.
   * @param expected The std::expected to check.
   * @param description Description of what was being tested (for error
   * messages).
   * @return The value inside the expected on success.
   */
  template <typename T>
  T &expectValid (std::expected<T, std::string> &expected,
                  std::string_view description)
  {
    ASSERT_TRUE (expected.has_value ())
        << "Expected success for: " << description
        << ", but got error: " << expected.error ();
    return expected.value ();
  }

  /**
   * @brief Verify that an expected result has an error.
   * @param expected The std::expected to check.
   * @param description Description of what was being tested (for error
   * messages).
   */
  template <typename T>
  void expectError (std::expected<T, std::string> &expected,
                    std::string_view description)
  {
    ASSERT_FALSE (expected.has_value ())
        << "Expected error for: " << description
        << ", but got success with value: "
        << (expected.has_value () ? expected.value () : "void");
  }
};

TEST_F (WorkoutIntegrationTest, ErgFileCreatesValidWorkout)
{
  std::filesystem::path tempPath = createTempFile (ergFileContent, ".erg");
  textFiles::ergFiles::ErgHandler handler (tempPath);
  std::expected<Workout, std::string> result = readFile (handler);

  // Verify Workout was created successfully
  ASSERT_TRUE (result.has_value ())
      << "ERG file parsing failed: " << result.error ();

  const Workout &workout = result.value ();

  // Verify workout name was parsed from file header
  ASSERT_EQ (handler.getWorkoutName (), workoutName)
      << "Workout name should match ERG file header";

  ASSERT_EQ (handler.getWorkoutNotes (), workoutNotes)
      << "Workout notes should match";

  // Verify FTP was set correctly
  ASSERT_EQ (workout.getFtp (), ftp)
      << "FTP should match value from ERG file header";

  // Verify intervals were parsed from cumulative duration format
  auto intervals = workout.getIntervals ();
  ASSERT_FALSE (intervals.empty ())
      << "ERG file should produce at least one interval";

  // Verify interval count matches expected number of phases
  // ERG file has 4 cumulative data points creating 3 phases
  ASSERT_EQ (intervals.size (), 2U) << "ERG file should contain 2 intervals";

  // Check units
  for (const auto &interval : intervals)
    {
      ASSERT_EQ (interval.getIntensity ().getType (), IntensityUnit::Watts)
          << "Units wrong in ERG file.";
    }

  // Check duration and intensity
  ASSERT_EQ (*spanAt (intervals, 0).getIntensity ().getWatts (), powerLow)
      << "First interval doesn't have the correct intensity";
  ASSERT_EQ (spanAt (intervals, 0).getDuration (), warmupDuration)
      << "First interval doesn't have the correct duration";
  ASSERT_EQ (*spanAt (intervals, 1).getIntensity ().getWatts (), powerHigh)
      << "First interval doesn't have the correct intensity";
  ASSERT_EQ (spanAt (intervals, 1).getDuration (), intervalDuration)
      << "First interval doesn't have the correct duration";
}

TEST_F (WorkoutIntegrationTest, MrcFileCreatesValidWorkout)
{
  std::filesystem::path tempPath = createTempFile (mrcFileContent, ".mrc");
  textFiles::mrcFiles::MrcHandler handler (tempPath);
  std::expected<Workout, std::string> result = readFile (handler);

  // Verify Workout was created successfully
  ASSERT_TRUE (result.has_value ())
      << "MRC file parsing failed: " << result.error ();

  const Workout &workout = result.value ();

  // Verify workout name was parsed from file header
  ASSERT_EQ (handler.getWorkoutName (), workoutName)
      << "Workout name should match MRC file header";

  ASSERT_EQ (handler.getWorkoutNotes (), workoutNotes)
      << "Workout notes should match";

  // Verify intervals were parsed from cumulative duration format
  auto intervals = workout.getIntervals ();
  ASSERT_FALSE (intervals.empty ())
      << "MRC file should produce at least one interval";

  // Verify interval count matches expected number of phases
  ASSERT_EQ (intervals.size (), 2U) << "MRC file should contain 2 intervals";

  // Verify intensity unit is PercentFTP for MRC files
  for (const Interval &interval : intervals)
    {
      ASSERT_EQ (interval.getIntensity ().getType (),
                 IntensityUnit::PercentFTP)
          << "MRC file intervals should use PercentFTP intensity unit";
    }

  // Check duration and intensity
  ASSERT_EQ (*spanAt (intervals, 0).getIntensity ().getPercentFTP (), relLow)
      << "First interval doesn't have the correct intensity";
  ASSERT_EQ (spanAt (intervals, 0).getDuration (), warmupDuration)
      << "First interval doesn't have the correct duration";
  ASSERT_EQ (*spanAt (intervals, 1).getIntensity ().getPercentFTP (), relHigh)
      << "First interval doesn't have the correct intensity";
  ASSERT_EQ (spanAt (intervals, 1).getDuration (), intervalDuration)
      << "First interval doesn't have the correct duration";
}

TEST_F (WorkoutIntegrationTest, PlanFileTests)
{
  std::filesystem::path tempPath = createTempFile (planFileContent, ".plan");
  textFiles::planFiles::PlanHandler handler (tempPath);
  std::expected<Workout, std::string> result = readFile (handler);

  // Verify Workout was created successfully
  ASSERT_TRUE (result.has_value ())
      << "Plan file parsing failed: " << result.error ();

  const Workout &workout = result.value ();

  // Verify workout name was parsed from file header
  ASSERT_EQ (handler.getWorkoutName (), workoutName)
      << "Workout name should match Plan file header";

  // Check Notes
  ASSERT_EQ (handler.getWorkoutNotes (), workoutNotes)
      << "Workout notes should match";

  // Verify intervals were parsed from Plan file format
  auto intervals = workout.getIntervals ();
  ASSERT_FALSE (intervals.empty ()) << "Plan file should have intervals";

  // Verify interval count matches expected number of intervals
  ASSERT_EQ (intervals.size (), 1U) << "Plan file should have 1 interval";
  ASSERT_EQ (spanAt (intervals, 0).getSubIntervals ().size (), 1)
      << "Plan file should have 1 subInterval";

  // Check repeats
  const auto &repVec = spanAt (intervals, 0).getRepeats ();
  ASSERT_EQ (repVec.size (), 1) << "Plan should have 1 Repeat";

  ASSERT_EQ (repVec.at (0).times, repeats)
      << std::format ("Plan doesn't have {}", repeats);
  ASSERT_EQ (repVec.at (0).begin, -1)
      << "Repeat doesn't start at parent interval";
  ASSERT_EQ (repVec.at (0).end, 0) << "Repeat should include subInterval";

  // Verify first interval
  ASSERT_EQ (spanAt (intervals, 0).getIntensity ().getType (),
             IntensityUnit::Watts)
      << "First interval should use Watts";
  ASSERT_EQ (spanAt (intervals, 0).getDuration (), warmupDuration)
      << "Incorrect duration for first interval";
  ASSERT_EQ (*spanAt (intervals, 0).getIntensity ().getWatts (Level::Low),
             powerLow)
      << "Incorrect intensity for first interval";
  ASSERT_EQ (*spanAt (intervals, 0).getIntensity ().getWatts (Level::High),
             powerHigh)
      << "Incorrect intensity for first interval";
  ASSERT_EQ (spanAt (intervals, 0).getDuration (), warmupDuration)
      << "Incorrect duration for fist interval";

  // Verify subInterval
  auto subInterval{ spanAt (intervals, 0).subIntervalAt (1) };
  ASSERT_EQ (subInterval.getIntensity ().getType (), IntensityUnit::PercentFTP)
      << "Second interval should use PercentFTP";
  ASSERT_EQ (*subInterval.getIntensity ().getPercentFTP (Level::Low), relLow)
      << "Second interval has incorrect intensity for Level::Low";
  ASSERT_EQ (*subInterval.getIntensity ().getPercentFTP (Level::High), relHigh)
      << "Second interval has incorrect intensity for Level::High";
  ASSERT_EQ (subInterval.getDuration (), intervalDuration)
      << "Second interval has incorrect duration";
}

// ============================================================================
// Error Handling Tests
// ============================================================================

TEST_F (WorkoutIntegrationTest, NonExistentFileReturnsError)
{
  // Test with non-existent file path
  std::filesystem::path nonExistentPath = "/nonexistent/path/workout.erg";
  textFiles::ergFiles::ErgHandler handler (nonExistentPath);
  std::expected<Workout, std::string> result = readFile (handler);

  ASSERT_FALSE (result.has_value ())
      << "Should return error for non-existent file";
  ASSERT_EQ (result.error (),
             "File /nonexistent/path/workout.erg does not exist.")
      << "Error message should indicate file not found";
}

TEST_F (WorkoutIntegrationTest, InvalidFileFormatReturnsError)
{
  // Create a file with invalid content (not matching any known format)
  std::string invalidContent
      = "This is not a valid workout file\nRandom content\n";
  std::filesystem::path tempPath = createTempFile (invalidContent, ".erg");

  textFiles::ergFiles::ErgHandler handler (tempPath);
  std::expected<Workout, std::string> result = readFile (handler);

  ASSERT_FALSE (result.has_value ())
      << "Should return error for invalid file format";
}

// ============================================================================
// openFile Error Propagation Tests
// ============================================================================
// Each test calls Workouts::openFile and asserts the exact error string
// produced by the failing step inside the openFile call chain.

TEST_F (WorkoutIntegrationTest, InvalidFileExtensionReturnsError)
{
  const std::filesystem::path invalidPath{ "/nonexistent/workout.txt" };
  const auto result{ openFile (invalidPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for invalid file extension";
  ASSERT_EQ (
      result.error (),
      "No valid Workout file extension for file /nonexistent/workout.txt.")
      << "Error should come from getFileType";
}

TEST_F (WorkoutIntegrationTest, FitCheckFileNonExistentReturnsError)
{
  const std::filesystem::path nonExistentPath{ "/nonexistent/missing.fit" };
  const auto result{ openFile (nonExistentPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for non-existent FIT file";
  ASSERT_EQ (result.error (), "Cannot open file missing.fit to read.")
      << "Error should come from FitHandler::checkFile";
}

TEST_F (WorkoutIntegrationTest, FitReadFileWrongFileTypeReturnsError)
{
  const std::filesystem::path tempPath{
    createTempFile (
        std::string (ActivityFitContent.begin (), ActivityFitContent.end ()),
        ".fit"),
  };
  const auto result{ openFile (tempPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for FIT file with wrong file type";
  ASSERT_EQ (result.error (), "Not a Workout file.")
      << "Error should come from FitHandler::readFile";
}

TEST_F (WorkoutIntegrationTest, PlanCheckFileNonExistentReturnsError)
{
  std::filesystem::path nonExistentPath{ "/nonexistent/missing.plan" };
  const auto result{ openFile (nonExistentPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for non-existent Plan file";
  ASSERT_EQ (result.error (), "File /nonexistent/missing.plan does not exist.")
      << "Error should come from TextHandler::checkFile";
}

TEST_F (WorkoutIntegrationTest, PlanReadFileMissingHeaderReturnsError)
{
  const std::filesystem::path tempPath{
    createTempFile (missingHeader, ".plan"),
  };
  const auto result{ openFile (tempPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for Plan file without header section";
  ASSERT_EQ (result.error (), "No token section found.")
      << "Error should come from TextHandler::readFile";
}

TEST_F (WorkoutIntegrationTest, ErgCheckFileNonExistentReturnsError)
{
  const std::filesystem::path nonExistentPath{ "/nonexistent/missing.erg" };
  const auto result{ openFile (nonExistentPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for non-existent ERG file";
  ASSERT_EQ (result.error (), "File /nonexistent/missing.erg does not exist.")
      << "Error should come from TextHandler::checkFile";
}

TEST_F (WorkoutIntegrationTest, ErgReadFileMissingHeaderReturnsError)
{
  const std::filesystem::path tempPath{
    createTempFile (missingHeader, ".erg"),
  };
  const auto result{ openFile (tempPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for ERG file without header section";
  ASSERT_EQ (result.error (), "No token section found.")
      << "Error should come from TextHandler::readFile";
}

TEST_F (WorkoutIntegrationTest, MrcCheckFileNonExistentReturnsError)
{
  const std::filesystem::path nonExistentPath{ "/nonexistent/missing.mrc" };
  const auto result{ openFile (nonExistentPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for non-existent MRC file";
  ASSERT_EQ (result.error (), "File /nonexistent/missing.mrc does not exist.")
      << "Error should come from TextHandler::checkFile";
}

TEST_F (WorkoutIntegrationTest, MrcReadFileMissingHeaderReturnsError)
{
  const std::filesystem::path tempPath{
    createTempFile (missingHeader, ".mrc"),
  };
  const auto result{ openFile (tempPath) };

  ASSERT_FALSE (result.has_value ())
      << "Should return error for MRC file without header section";
  ASSERT_EQ (result.error (), "No token section found.")
      << "Error should come from TextHandler::readFile";
}

// ============================================================================
// FIT Repeat Regression Tests
// ============================================================================
// The FIT reader used to derive Repeat.begin/end from the flat step index
// instead of the parent-anchored coordinate system (-1 = parent, 0..n-1 =
// sub-intervals). Any file whose repeated parent was not the first interval
// made Interval::addRepeat throw, and the by-value catch reduced the reason
// to "std::exception".

TEST_F (WorkoutIntegrationTest, FitRepeatAfterFirstIntervalRoundTrip)
{
  // Regression test for the Schwelle.fit failure: warmup first, then a
  // repeated parent with one sub-interval.
  Workout workout{ "Schwelle", "3x12 min." };
  workout.addInterval (Interval{
      Intensity{ IntensityPair{ powerLow, powerHigh }, IntensityUnit::Watts },
      warmupDuration });
  Interval parent{ Intensity{ IntensityPair{ relHigh, relHigh },
                              IntensityUnit::PercentFTP },
                   intervalDuration };
  parent.addSubInterval (Interval{
      Intensity{ IntensityPair{ relLow, relLow }, IntensityUnit::PercentFTP },
      intervalDuration });
  parent.addRepeat (Repeat{ .begin = -1, .end = 0, .times = repeats });
  workout.addInterval (std::move (parent));

  const std::filesystem::path tempPath{ std::format ("/tmp/workout_test_{}{}",
                                                     std::rand (), ".fit") };
  m_tempFiles.push_back (tempPath);
  const auto saved{ workout.saveFile (tempPath) };
  ASSERT_TRUE (saved.has_value ())
      << "Fixture write failed: " << saved.error ();

  const auto result{ openFile (tempPath) };
  ASSERT_TRUE (result.has_value ())
      << "Valid FIT file must open: " << result.error ();

  const auto &intervals{ result->getIntervals () };
  ASSERT_EQ (intervals.size (), std::size_t{ 2 })
      << "Warmup and repeated parent remain top level";
  ASSERT_EQ (intervals.front ().getDuration (), warmupDuration);

  const auto &parentInterval{ intervals.back () };
  ASSERT_EQ (parentInterval.getDuration (), intervalDuration);
  ASSERT_EQ (parentInterval.getSubIntervals ().size (), std::size_t{ 1 });
  const auto &parentRepeats{ parentInterval.getRepeats () };
  ASSERT_EQ (parentRepeats.size (), std::size_t{ 1 });
  ASSERT_EQ (parentRepeats.front ().begin, std::ptrdiff_t{ -1 })
      << "Repeat starts at the parent interval";
  ASSERT_EQ (parentRepeats.front ().end, std::ptrdiff_t{ 0 })
      << "Repeat covers the single sub-interval";
  ASSERT_EQ (parentRepeats.front ().times, repeats);
}

TEST_F (WorkoutIntegrationTest, FitMultipleRepeatBlocksRoundTrip)
{
  // Two repeat blocks: the second repeat's flat step index (4) differs from
  // its collapsed list position (2), so the flat index must be translated.
  Workout workout{ "DoppelRepeat", "Two repeat blocks." };
  workout.addInterval (Interval{
      Intensity{ IntensityPair{ powerLow, powerHigh }, IntensityUnit::Watts },
      warmupDuration });

  Interval firstParent{ Intensity{ IntensityPair{ relHigh, relHigh },
                                   IntensityUnit::PercentFTP },
                        intervalDuration };
  firstParent.addSubInterval (Interval{
      Intensity{ IntensityPair{ relLow, relLow }, IntensityUnit::PercentFTP },
      intervalDuration });
  firstParent.addRepeat (Repeat{ .begin = -1, .end = 0, .times = repeats });
  workout.addInterval (std::move (firstParent));

  Interval secondParent{ Intensity{ IntensityPair{ relHigh, relHigh },
                                    IntensityUnit::PercentFTP },
                         intervalDuration };
  secondParent.addSubInterval (Interval{
      Intensity{ IntensityPair{ relLow, relLow }, IntensityUnit::PercentFTP },
      intervalDuration });
  secondParent.addRepeat (Repeat{ .begin = -1, .end = 0, .times = repeats });
  workout.addInterval (std::move (secondParent));

  const std::filesystem::path tempPath{ std::format ("/tmp/workout_test_{}{}",
                                                     std::rand (), ".fit") };
  m_tempFiles.push_back (tempPath);
  const auto saved{ workout.saveFile (tempPath) };
  ASSERT_TRUE (saved.has_value ())
      << "Fixture write failed: " << saved.error ();

  const auto result{ openFile (tempPath) };
  ASSERT_TRUE (result.has_value ())
      << "Valid FIT file with two repeat blocks must open: "
      << result.error ();

  const auto &intervals{ result->getIntervals () };
  ASSERT_EQ (intervals.size (), std::size_t{ 3 });
  ASSERT_EQ (intervals[1].getSubIntervals ().size (), std::size_t{ 1 });
  ASSERT_EQ (intervals[1].getRepeats ().size (), std::size_t{ 1 });
  ASSERT_EQ (intervals[1].getRepeats ().front ().times, repeats);
  ASSERT_EQ (intervals[2].getSubIntervals ().size (), std::size_t{ 1 });
  ASSERT_EQ (intervals[2].getRepeats ().size (), std::size_t{ 1 });
  ASSERT_EQ (intervals[2].getRepeats ().front ().times, repeats);
}

// ============================================================================
// Exception Propagation Tests
// ============================================================================
// Exceptions thrown inside the read chain must surface with their exact
// message; catching them by value used to slice them to "std::exception".

TEST_F (WorkoutIntegrationTest, FitZeroRepeatsExceptionMessageReachesCaller)
{
  // A repeat step with zero repetitions violates the Interval::addRepeat
  // precondition; its exception must reach the caller unchanged.
  const std::filesystem::path tempPath{ std::format ("/tmp/workout_test_{}{}",
                                                     std::rand (), ".fit") };
  m_tempFiles.push_back (tempPath);

  // std::ios::in is required for the encoder to calculate the file CRC.
  std::fstream fileStream{ tempPath, std::ios::in | std::ios::out
                                         | std::ios::binary
                                         | std::ios::trunc };
  ASSERT_TRUE (fileStream.is_open ());
  fit::Encode encoder{ fit::ProtocolVersion::V20 };
  encoder.Open (fileStream);

  fit::FileIdMesg fileId;
  fileId.SetManufacturer (FIT_MANUFACTURER_DEVELOPMENT);
  fileId.SetType (FIT_FILE_WORKOUT);
  fileId.SetProduct (1);
  constexpr long fixedTimeCreated{ 1167609600 };
  fileId.SetTimeCreated (fixedTimeCreated);
  encoder.Write (fileId);

  fit::WorkoutStepMesg parentStep;
  parentStep.SetIntensity (FIT_INTENSITY_ACTIVE);
  parentStep.SetDurationType (FIT_WKT_STEP_DURATION_TIME);
  constexpr uint32_t msecPerSec{ 1000 };
  parentStep.SetDurationValue (warmupDuration.count () * msecPerSec);
  parentStep.SetTargetType (FIT_WKT_STEP_TARGET_POWER);
  parentStep.SetCustomTargetPowerLow (powerLow);
  parentStep.SetCustomTargetPowerHigh (powerHigh);
  parentStep.SetMessageIndex (0);
  encoder.Write (parentStep);

  fit::WorkoutStepMesg repeatStep;
  repeatStep.SetDurationType (FIT_WKT_STEP_DURATION_REPEAT_UNTIL_STEPS_CMPLT);
  repeatStep.SetDurationValue (0);
  repeatStep.SetTargetValue (0);
  repeatStep.SetMessageIndex (1);
  encoder.Write (repeatStep);

  // FIT_BOOL true is 1; the SDK does not export it through the module.
  constexpr int encodeSucceeded{ 1 };
  ASSERT_EQ (static_cast<int> (encoder.Close ()), encodeSucceeded);

  const auto result{ openFile (tempPath) };
  ASSERT_FALSE (result.has_value ())
      << "Repeat with zero repetitions must fail";
  ASSERT_EQ (result.error (), "Repeat::times must be at least 1.")
      << "The exception message must survive, not 'std::exception'";
}

TEST_F (WorkoutIntegrationTest, FitUndecodableFileReturnsDecodeReason)
{
  // Garbage content makes the SDK throw during decode; the reason must reach
  // the caller instead of a sliced "std::exception".
  const std::filesystem::path tempPath{ createTempFile (
      "This is not a FIT file at all.", ".fit") };
  const auto result{ openFile (tempPath) };

  ASSERT_FALSE (result.has_value ()) << "Garbage content must fail to decode";
  ASSERT_NE (result.error (), "std::exception")
      << "The SDK exception message must survive";
  ASSERT_FALSE (result.error ().empty ())
      << "The decode failure needs a reason";
}

TEST_F (WorkoutIntegrationTest, PlanZeroRepeatTimesReturnsError)
{
  // REPEAT=0 violates the Interval::addRepeat precondition; the plan reader
  // must forward the exception reason instead of swallowing it.
  const std::string invalidRepeatContent{ std::format (
      "=HEADER=\n"
      "NAME={}\n"
      "DURATION={}\n"
      "\n=STREAM=\n"
      "\n=INTERVAL=\n"
      "REPEAT=0\n"
      "\n=SUBINTERVAL=\n"
      "PWR_LO={}\n"
      "PWR_HI={}\n"
      "MESG_DURATION_SEC>={}?EXIT\n",
      workoutName, std::to_string (intervalDuration.count ()), powerLow,
      powerHigh, intervalDuration.count ()) };
  const std::filesystem::path tempPath{ createTempFile (invalidRepeatContent,
                                                        ".plan") };
  const auto result{ openFile (tempPath) };

  ASSERT_FALSE (result.has_value ()) << "REPEAT=0 must produce an error";
  ASSERT_NE (result.error ().find ("Repeat::times must be at least 1."),
             std::string::npos)
      << "Error should carry the exception reason";
}

// ============================================================================
// Test Fixture: BikeStressScoreTest
// ============================================================================

/**
 * @brief Test fixture for the Bike Stress Score, normalized power and
 * Bike Intensity calculations.
 */
class BikeStressScoreTest : public ::testing::Test
{
protected:
  static constexpr uint16_t maxWatts{ 2000 };
  static constexpr std::chrono::seconds maxDuration{ 10 * secInHour };
  static constexpr uint16_t fullFtpPercent{ 100 };
  static constexpr uint16_t hardFtpPercent{ 110 };
  static constexpr uint16_t easyFtpPercent{ 90 };
  static constexpr uint16_t twiceFtpWatts{ 2 * ftp };
  static constexpr uint16_t heartRateBpm{ 150 };

  void SetUp () override { setFtp (ftp); }
  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  Workout workout;
};

TEST_F (BikeStressScoreTest, BikeStressScore100)
{
  workout.addInterval (
      Interval{ Intensity{ fullFtpPercent, IntensityUnit::PercentFTP }, 1h });

  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_TRUE (bikeStressScore.has_value ()) << bikeStressScore.error ();
  EXPECT_EQ (bikeStressScore.value (), 100);

  const auto normalized{ workout.getNormalizedPower () };
  EXPECT_EQ (normalized.value (), ftp);
}

TEST_F (BikeStressScoreTest, BikeStressScore1)
{
  workout.addInterval (
      Interval{ Intensity{ fullFtpPercent, IntensityUnit::PercentFTP }, 36s });

  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_TRUE (bikeStressScore.has_value ()) << bikeStressScore.error ();
  EXPECT_EQ (bikeStressScore.value (), 1);
}

TEST_F (BikeStressScoreTest, BikeStressScoreUpperBound)
{
  workout.addInterval (
      Interval{ Intensity{ maxWatts, IntensityUnit::Watts }, maxDuration });

  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_TRUE (bikeStressScore.has_value ()) << bikeStressScore.error ();
  // Bike Intensity = 2000 / 300, Bike Stress Score = Bike Intensity² ·
  // 36000 / 3600 · 100 = 44444.44 -> 44444
  EXPECT_EQ (bikeStressScore.value (), 44444);
}

TEST_F (BikeStressScoreTest, RepeatedShortTests)
{
  Workout workout;
  // 2 x (45s @ 110% FTP / 20s @ 90% FTP) with FTP = 300 W:
  // NP = (Σ P⁴·t / Σt)^(1/4) = 315 W, Bike Intensity = NP / FTP = 1.05,
  // Bike Stress Score = Bike Intensity² · 130 / 3600 · 100 = 4. (The
  // average power is 311.5 W, so NP differs measurably from the plain
  // average.)
  Interval interval{ Intensity{ hardFtpPercent, IntensityUnit::PercentFTP },
                     45s };
  interval.addSubInterval (
      Interval{ Intensity{ easyFtpPercent, IntensityUnit::PercentFTP }, 20s });
  interval.addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  workout.addInterval (std::move (interval));

  const auto np{ workout.getNormalizedPower () };
  ASSERT_TRUE (np.has_value ()) << np.error ();
  EXPECT_EQ (np.value (), 315U);
  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_TRUE (bikeStressScore.has_value ()) << bikeStressScore.error ();
  EXPECT_EQ (bikeStressScore.value (), 4U);
  const auto bikeIntensity{ workout.getBikeIntensity () };
  ASSERT_TRUE (bikeIntensity.has_value ()) << bikeIntensity.error ();
  EXPECT_NEAR (bikeIntensity.value (), 1.05, 0.001);
}

TEST_F (BikeStressScoreTest, HighLevelUsesTheHighTargetValue)
{
  Workout workout;
  workout.addInterval (Interval{
      Intensity{ IntensityPair{ ftp, twiceFtpWatts }, IntensityUnit::Watts },
      3600s });

  const auto bikeStressScore{ workout.getBikeStressScore (Level::High) };
  ASSERT_TRUE (bikeStressScore.has_value ()) << bikeStressScore.error ();
  // High level: NP = 600 W, Bike Intensity = 2, Bike Stress Score =
  // 2² · 3600 / 3600 · 100 = 400
  EXPECT_EQ (bikeStressScore.value (), 400);
}
/*
TEST_F (BikeStressScoreTest, ExactlyTenPercentOfFtpIsStillValid)
{
  const auto workout {makeWorkout (ftp / 10, 3600s)};

  const auto bikeStressScore {workout.getBikeStressScore ()};
  ASSERT_TRUE (bikeStressScore.has_value ()) << bikeStressScore.error ();
  EXPECT_EQ (bikeStressScore.value (), 10);
}

TEST_F (BikeStressScoreTest, MoreThanMaxWattsIsRejected)
{
  const auto workout {makeWorkout (maxWatts + 1, 3600s)};

  const auto bikeStressScore {workout.getBikeStressScore ()};
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "That is something even Tadej Pogačar wouldn't survive, "
             "it is called training, not killing!");
}

TEST_F (BikeStressScoreTest, MoreThanMaxDurationIsRejected)
{
  const auto workout {makeWorkout (ftp, maxDuration + 1s)};

  const auto bikeStressScore {workout.getBikeStressScore ()};
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "That is something even Tadej Pogačar wouldn't survive, "
             "it is called training, not killing!");
}

TEST_F (BikeStressScoreTest, LessThanTenPercentOfFtpIsRejected)
{
  const auto workout {makeWorkout (ftp / 10 - 1, 3600s)};

  const auto bikeStressScore {workout.getBikeStressScore ()};
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "You probably want to train, that is not even relaxing any
more!");
}

TEST_F (BikeStressScoreTest, MissingFtpIsRejected)
{
  setFtp (0);
  const auto workout {makeWorkout (ftp, 3600s)};

  const auto bikeStressScore {workout.getBikeStressScore ()};
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "Please provide a valid ftp or maxHeartRate "
             "first before setting power or heartrate");
}
 */
TEST_F (BikeStressScoreTest, EmptyWorkoutIsRejected)
{
  Workout workout;

  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "No intervals to calculate the Bike Stress Score.");
}

/* TEST_F (BikeStressScoreTest, TssOverflowIsRejected)
{
  setFtp (1);
  const auto workout {makeWorkout (maxWatts, maxDuration)};

  const auto bikeStressScore {workout.getBikeStressScore ()};
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "That is something even Tadej Pogačar wouldn't survive, "
             "it is called training, not killing!");
} */

TEST_F (BikeStressScoreTest, IntervalWithoutIntensityIsRejected)
{
  Workout workout;
  workout.addInterval (Interval{});

  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (bikeStressScore.error (),
             "Please provide an intensity for every interval before "
             "calculating the Bike Stress Score.");
}

TEST_F (BikeStressScoreTest, HeartRateIntervalIsRejected)
{
  Workout workout;
  workout.addInterval (
      Interval{ Intensity{ heartRateBpm, IntensityUnit::HeartRateBPM },
                std::chrono::seconds{ secInHour } });

  const auto bikeStressScore{ workout.getBikeStressScore () };
  ASSERT_FALSE (bikeStressScore.has_value ());
  EXPECT_EQ (
      bikeStressScore.error (),
      "The Bike Stress Score can only be calculated from power intervals, "
      "not heart rate intervals.");
}

/**
 * @brief Test fixture for the total duration calculation.
 */
class TotalDurationTest : public ::testing::Test
{
protected:
  static constexpr uint16_t fullFtpPercent{ 100 };
  static constexpr uint16_t easyFtpPercent{ 90 };

  void SetUp () override { setFtp (ftp); }
  // TEST_F bodies live in a derived class; members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  Workout workout;
};

TEST_F (TotalDurationTest, EmptyWorkoutHasZeroDuration)
{ EXPECT_EQ (workout.getTotalDuration (), 0s); }

TEST_F (TotalDurationTest, SingleIntervalCountsItsDurationOnce)
{
  workout.addInterval (Interval{
      Intensity{ fullFtpPercent, IntensityUnit::PercentFTP }, 300s });

  EXPECT_EQ (workout.getTotalDuration (), 300s);
}

TEST_F (TotalDurationTest, SubIntervalsCountAsIndividualSegments)
{
  Interval interval{ Intensity{ fullFtpPercent, IntensityUnit::PercentFTP },
                     600s };
  interval.addSubInterval (Interval{
      Intensity{ easyFtpPercent, IntensityUnit::PercentFTP }, 300s });
  workout.addInterval (std::move (interval));

  EXPECT_EQ (workout.getTotalDuration (), 900s);
}

TEST_F (TotalDurationTest, RepeatedBlocksExpandTheDuration)
{
  // 2 x (45 s parent with a 20 s sub-interval): the parent-sub sequence
  // repeats twice, so 2 * (45 + 20) = 130 s.
  Interval interval{ Intensity{ fullFtpPercent, IntensityUnit::PercentFTP },
                     45s };
  interval.addSubInterval (
      Interval{ Intensity{ easyFtpPercent, IntensityUnit::PercentFTP }, 20s });
  interval.addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  workout.addInterval (std::move (interval));

  EXPECT_EQ (workout.getTotalDuration (), 130s);
}

TEST_F (TotalDurationTest, MultipleIntervalsSumUp)
{
  workout.addInterval (Interval{
      Intensity{ fullFtpPercent, IntensityUnit::PercentFTP }, 600s });
  workout.addInterval (Interval{
      Intensity{ easyFtpPercent, IntensityUnit::PercentFTP }, 300s });

  EXPECT_EQ (workout.getTotalDuration (), 900s);
}

TEST (WorkoutRepeat, RepeatTest)
{
  Workout workout;
  workout.addInterval (Interval{ Intensity{ 1, IntensityUnit::Watts }, 2s });
  {
    Interval interval{ Intensity{ 2, IntensityUnit::Watts }, 3s };
    interval.addSubInterval (
        Interval{ Intensity{ 3, IntensityUnit::Watts }, 4s });
    interval.addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
    workout.addInterval (std::move (interval));
  }
  uintType cumIntensites{};
  std::chrono::seconds totalTime{};
  for (const auto &interval : workout)
    {
      cumIntensites += *interval.getIntensity ().getWatts ();
      totalTime += interval.getDuration ();
    }
  EXPECT_EQ (cumIntensites, 11);
  EXPECT_EQ (totalTime, 16s);
}

} // namespace Workouts
