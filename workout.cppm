export module workoutlib;

export import common;
export import intensity;
export import interval;

import trainingdatawriter;

import file_concept;
import filehandling;
import textfiles;
import fitfiles;

import config;
import std;
import fitmodule;
import std.compat;

/**
 * @brief Library for defining, managing, and serializing workout
 * routines for cyclists.
 *
 * This library provides structures for defining and managing workout routines
 * composed of timed intervals. It supports reading and writing Garmin Fit,
 * Wahoo Plan, Erg and MRC files.
 *
 * Core Components:
 * * **`Workout`**: Contains workout name, workout notes, the Bike Stress
 * Score and a collection of `Interval`s.
 * * **`Interval`**: Defines the duration, intensity, and optional repetition
 * structure of a single training segment, supporting nested sub-intervals.
 *
 *
 * Tests are in the testing subdirectory. A helper macro is used to export
 * internal functions only for testing purposes.
 */

namespace Workouts
{

/*
Requirements for a FileHandler class to provide a new file format:
- It has a constructor that takes a std::filesystem::path which can be used
to access the file content, e.g. by using std::ifstream
- It has a std::expected<void, std::string> public checkFile() function which
can return a std::unexpected<std::string> error message if the file cannot be
opened
- It has a public std::expected<std::string, std::string> getWorkoutName()
function that opens the file and returns the workout name as a std::string
- It has a public std::expected<std::string, std::string> getWorkoutNotes()
function that if implemented looks for workout notes which it returns as a
std::string
- It has a public std::expected<std::vector<Interval>> function that return a
vector of Interval. This vector is moved to Workout and Workout is returned by
Workouts::readFile.

- Writing Workout to a file is done by calling
Workout::saveFile(std::filesystem::path()) which calls its internal writeFile
function. It calls
- FileHandler.writeName(std::string_view name),
- FileHandler.writeNotes(std::string_view notes)
- FileHandler.writeIntervals(std::span<Interval> intervals)
Each function returns std::expected<void, std::string> with a std::string error
message in case of any failures.
Thus also these functions have to be declared and implemented in the
FileHandler class.

These requirements are enforced through the FileHandlerC concept declared in
the common module. The existence and correct function parameters for the
writing functions are required by the type system. Doing this by using the
concept is not feasible because this would require knowlegde of Interval in
the common module.

Apart from writing this FileHandler class the new file type
has to be added to the fileextension array and FileType enum in
filehandling.cppm. The FileType enum is used by openFile to select the correct
FileHandler to call readFile with.

An instance of Workout is either created by calling its constructors and using
the setter functions to create Interval data or by calling openFile with the
desired std::filesystem::path file.
*/

#if TESTING == TRUE
#define EXPORT_TEST export
// A constexpr template function cannot modify access modifiers
// So cpp guideline ES.31 does not apply here
// NOLINTNEXTLINE
#define EXPOSE_TEST_IMPL(...)                                                 \
public:                                                                       \
  __VA_ARGS__                                                                 \
private:

// NOLINTNEXTLINE
#define EXPOSE_TEST(...)                                                      \
  /* NOLINTBEGIN */                                                           \
  EXPOSE_TEST_IMPL (__VA_ARGS__)                                              \
  /* NOLINTEND */

#else
#define EXPOSE_TEST(x) x
#define EXPORT_TEST
#endif

export class Workout;

using WorkoutReturn = std::expected<Workout, std::string>;
using StatsPair = std::pair<uintType, uintType>;
using BikeIntensityPair = std::pair<double, double>;

constexpr std::string_view msgNoFtp{
  "Please provide a valid ftp or maxHeartRate "
  "first before setting power or heartrate"
};
constexpr std::string_view msgEmpty{
  "No intervals to calculate the Bike Stress Score."
};
constexpr std::string_view msgNoIntensity{
  "Please provide an intensity for every interval before "
  "calculating the Bike Stress Score."
};
constexpr std::string_view msgNotPower{
  "The Bike Stress Score can only be calculated from power intervals, "
  "not heart rate intervals."
};
constexpr std::string_view msgTooExtreme{
  "That is something even Tadej Pogačar wouldn't survive, "
  "it is called training, not killing!"
};
constexpr std::string_view msgTooRelaxed{
  "You probably want to train, that is not even relaxing any more!"
};

class Workout
{
public:
  Workout () = default;
  explicit Workout (std::string_view workoutName) : m_workoutName (workoutName)
  {}

  explicit Workout (std::string_view workoutName, std::string_view notes)
      : m_workoutName (workoutName), m_notes (notes)
  {}

  voidReturn saveFile (std::filesystem::path file)
  {
    return getFileType (file).and_then (
        [&file, this] (auto fileType)
          {
            using namespace fitFiles;
            using namespace textFiles;
            using namespace planFiles;
            using namespace ergFiles;
            using namespace mrcFiles;
            switch (fileType)
              {
              case FileType::Fit: return writeFile (FitHandler (file), file);
              case FileType::Plan: return writeFile (PlanHandler (file), file);
              case FileType::Erg: return writeFile (ErgHandler (file), file);
              case FileType::Mrc: return writeFile (MrcHandler (file), file);
              }
          });
  }
  void addInterval (Interval &&interval)
  {
    invalidateStats ();
    m_intervals.emplace_back (std::move (interval));
  }

  void setIntervals (Intervals &&intervals)
  {
    invalidateStats ();
    m_intervals.clear ();
    m_intervals = std::move (intervals);
  }

  void removeIntervals (const Intervals::iterator &from,
                        // NOLINTNEXTLINE
                        const Intervals::iterator &to)
  {
    invalidateStats ();
    m_intervals.erase (from, to);
  }

  std::string getName () const { return m_workoutName; }

  void setName (std::string_view name) { m_workoutName = name; }

  std::string getNotes () const { return m_notes; }

  void setNotes (std::string_view notes) { m_notes = notes; }

  static uint16_t getFtp () { return TrainingData::instance ().getFtp (); }

  static void setFtp (uint16_t ftp) { Workouts::setFtp (ftp); }

  static uint8_t getMaxHeartRate ()
  { return TrainingData::instance ().getMaxHeartRate (); }

  static void setMaxHeartRate (uint8_t heartRate)
  { Workouts::setMaxHeartRate (heartRate); }

  static uint8_t getMinHeartRate ()
  { return TrainingData::instance ().getMinHeartRate (); }

  static void setMinHeartRate (uint8_t heartRate)
  { Workouts::setMinHeartRate (heartRate); }

  // The view is recalculated in cbegin because mutations inside Interval
  // (repeats, sub-intervals, intensity, duration, copy/move) invalidate it
  // and no callback from Interval to Workout exists.
  constexpr auto begin () const
  {
    m_intervalView = std::ranges::views::join (
        std::ranges::ref_view<const Intervals>{ m_intervals });
    return std::ranges::begin (m_intervalView);
  }

  constexpr auto end () const { return std::ranges::end (m_intervalView); }
  auto getIntervals () const { return std::span{ m_intervals }; }

  /**
   * @brief Resolves an interval path to the matching interval.
   *
   * The path starts with a top-level interval index, followed by
   * sub-interval indices for deeper nesting. Every step is bounds-checked;
   * an invalid path yields an error instead of undefined behavior. Deducing
   * this lets a single implementation serve both const and mutable access:
   * the returned pointer's constness follows the object the method is called
   * on, so no separate mutable or const overload is needed.
   *
   * @param path Top-level index followed by sub-interval indices.
   * @return Pointer to the interval, or an error message for an invalid path.
   */
  auto intervalAt (this auto &&self,
                   std::span<const std::size_t> path) noexcept
      -> std::expected<
          std::conditional_t<
              std::is_const_v<std::remove_reference_t<decltype (self)>>,
              const Interval *, Interval *>,
          std::string>
  {
    if (path.empty ())
      {
        return std::unexpected (std::string ("empty interval path"));
      }

    auto &intervals{ self.m_intervals };
    if (spanAt (path, 0) >= intervals.size ())
      {
        return std::unexpected (
            std::format ("interval {} out of range", spanAt (path, 0)));
      }

    auto *interval{ std::addressof (intervals.at (spanAt (path, 0))) };
    for (std::size_t depth{ 1 }; depth < path.size (); ++depth)
      {
        auto &subIntervals{ interval->getSubIntervals () };
        if (spanAt (path, depth) >= subIntervals.size ())
          {
            return std::unexpected (std::format (
                "sub-interval {} out of range", spanAt (path, depth)));
          }
        interval = std::addressof (subIntervals.at (spanAt (path, depth)));
      }
    return interval;
  }

  /**
   * @brief Calculates the workout's normalized power.
   *
   * NP = (Σ P⁴·t / Σt)^(1/4), where P is the interval's power in
   * watts and t its duration in seconds: the fourth root of the sum
   * of every interval's power raised to the fourth, weighted by its
   * duration, divided by the total duration.
   *
   * @param level Intensity level used to evaluate each interval's power.
   * @return The normalized power in watts, or an error message if the
   * workout cannot be evaluated.
   */
  [[nodiscard]] uintReturn getNormalizedPower (Level level = Level::Low)
  {
    return computeStats ().transform (
        [this, level]
          {
            const auto &normalized{ m_normalized.value () };
            return level == Level::Low ? normalized.first : normalized.second;
          });
  }

  /**
   * @brief Calculates the workout's Bike Stress Score.
   *
   * Bike Stress Score = (totalDuration · NP · Bike Intensity) /
   * (FTP · secInHour) · 100, where Bike Intensity = NP / FTP, which
   * simplifies to Bike Intensity² · totalDuration / secInHour · 100.
   *
   * @param level Intensity level used to evaluate each interval's power.
   * @return The Bike Stress Score or an error message if the workout
   * cannot be evaluated.
   */
  [[nodiscard]] uintReturn getBikeStressScore (Level level = Level::Low)
  {
    return computeStats ().transform (
        [this, level]
          {
            const auto &bikeStressScore{ m_bikeStressScore.value () };
            return level == Level::Low ? bikeStressScore.first
                                       : bikeStressScore.second;
          });
  }

  /**
   * @brief Calculates the workout's Bike Intensity.
   *
   * The Bike Intensity is the ratio of the normalized power to the
   * FTP: Bike Intensity = NP / FTP. Together with the duration it
   * determines the Bike Stress Score (Bike Stress Score =
   * Bike Intensity² · totalDuration / secInHour · 100).
   *
   * @param level Intensity level used to evaluate each interval's power.
   * @return The Bike Intensity, or an error message if the workout
   * cannot be evaluated.
   */
  [[nodiscard]] doubleReturn getBikeIntensity (Level level = Level::Low)
  {
    return computeStats ().transform (
        [this, level]
          {
            const auto &factor{ m_bikeIntensity.value () };
            return level == Level::Low ? factor.first : factor.second;
          });
  }

  /**
   * @brief Calculates the workout's total duration.
   *
   * Sums the duration of every segment of the flattened interval view:
   * parent intervals, sub-intervals and every repeated copy each count
   * individually, mirroring the traversal the statistics use. An empty
   * workout has a total duration of zero seconds; there is no failure
   * case, so the result is a plain value rather than an expected.
   *
   * @return The total duration of all segments in seconds.
   */
  [[nodiscard]] std::chrono::seconds getTotalDuration () const
  {
    std::chrono::seconds totalDuration{ 0 };
    // Iterate the flattened interval view so that sub-intervals and
    // repeated blocks are counted as individual segments.
    for (const auto &interval : *this)
      {
        totalDuration += interval.getDuration ();
      }
    return totalDuration;
  }

private:
  EXPOSE_TEST (voidReturn writeFile (FileHandlerC auto &&fileHandler,
                                     const std::filesystem::path &file) {
    fileHandler.setWorkoutName (m_workoutName);
    fileHandler.setWorkoutNotes (m_notes);
    return fileHandler.writeFile (file, m_workoutName, m_notes, m_intervals);
  })

private:
  /**
   * @brief Validates a single interval segment against the global limits.
   *
   * Checks, in this order: that an intensity is present, that it is a
   * power value and not a heart rate, that watts resolve for both levels,
   * that power and duration stay within the limits, and that both levels
   * are at least minPercent of the FTP.
   *
   * @param interval The segment to validate.
   * @param ftp FTP used for the minimum percent check.
   * @return Nothing on success, or the error of the first failed check.
   */
  [[nodiscard]] static voidReturn checkInterval (const Interval &interval,
                                                 const PowerType ftp)
  {
    if (interval.getIntensity () == Intensity ())
      {
        return std::unexpected (std::string (msgNoIntensity));
      }
    const Intensity &intensity{ interval.getIntensity () };
    if (enumVal (intensity.getType ()) >= heartRateOffset)
      {
        return std::unexpected (std::string (msgNotPower));
      }
    const auto low{ intensity.getWatts (Level::Low) };
    if (!low.has_value ())
      {
        return std::unexpected (low.error ());
      }
    const auto high{ intensity.getWatts (Level::High) };
    if (!high.has_value ())
      {
        return std::unexpected (high.error ());
      }
    const uint32_t duration{
      static_cast<uint32_t> (interval.getDuration ().count ()),
    };
    if (low.value () > maxWatts || high.value () > maxWatts
        || duration > maxDuration)
      {
        return std::unexpected (std::string (msgTooExtreme));
      }
    if (low.value () * minPercent < ftp || high.value () * minPercent < ftp)
      {
        return std::unexpected (std::string (msgTooRelaxed));
      }
    return {};
  }

  /**
   * @brief Computes the workout's normalized power, Bike Intensity and
   * Bike Stress Score for both levels and caches the results until the
   * intervals change.
   *
   * Formulas, per level:
   * - Normalized power: NP = (Σ P⁴·t / Σt)^(1/4), where P is the
   *   interval's power in watts and t its duration in seconds
   * - Bike Intensity = NP / FTP
   * - Bike Stress Score = (totalDuration · NP · Bike Intensity) /
   *   (FTP · secInHour) · 100, which simplifies to
   *   Bike Intensity² · totalDuration / secInHour · 100.
   *
   * Both levels are validated against the same limits; if either level
   * fails, the whole computation fails and nothing is cached.
   */
  [[nodiscard]] voidReturn computeStats ()
  {
    if (m_normalized.has_value () && m_bikeStressScore.has_value ()
        && m_bikeIntensity.has_value ())
      {
        return {};
      }

    const PowerType ftp{ TrainingData::instance ().getFtp () };
    if (ftp == 0)
      {
        return std::unexpected (std::string (msgNoFtp));
      }
    if (m_intervals.empty ())
      {
        return std::unexpected (std::string (msgEmpty));
      }

    long double sumLow{ 0L };
    long double sumHigh{ 0L };
    uint32_t totalDuration{ 0 };
    // Iterate the flattened interval view so that sub-intervals and
    // repeated blocks are evaluated as individual segments.
    for (const auto &interval : *this)
      {
        const auto check{ checkInterval (interval, ftp) };
        if (!check.has_value ())
          {
            return std::unexpected (check.error ());
          }
        const auto low{ interval.getIntensity ().getWatts (Level::Low) };
        const auto high{ interval.getIntensity ().getWatts (Level::High) };
        const uint32_t duration{
          static_cast<uint32_t> (interval.getDuration ().count ()),
        };
        // Power raised to the fourth, weighted by the segment duration:
        // the unnormalized NP numerator.
        constexpr double powerExponent{ 4.0 };
        sumLow += std::pow (low.value (), powerExponent) * duration;
        sumHigh += std::pow (high.value (), powerExponent) * duration;
        totalDuration += duration;
      }
    // NP = (Σ P⁴·t / Σt)^(1/4)
    const long double npLow{ std::pow (sumLow / totalDuration, 0.25L) };
    const long double npHigh{ std::pow (sumHigh / totalDuration, 0.25L) };
    const uintType normalizedLow{ static_cast<uintType> (std::round (npLow)) };
    const uintType normalizedHigh{
      static_cast<uintType> (std::round (npHigh)),
    };
    // Bike Intensity = NP / FTP
    const long double bikeIntensityLow{ npLow / ftp };
    const long double bikeIntensityHigh{ npHigh / ftp };
    // Bike Stress Score = (totalDuration · NP · Bike Intensity) /
    // (FTP · secInHour) · 100, which simplifies to
    // Bike Intensity² · totalDuration / secInHour · 100
    constexpr int bikeStressScoreScale{ 100 };
    const long double bikeStressScoreLow{
      std::pow (bikeIntensityLow, 2L) * totalDuration / secInHour
          * bikeStressScoreScale,
    };
    const long double bikeStressScoreHigh{
      std::pow (bikeIntensityHigh, 2L) * totalDuration / secInHour
          * bikeStressScoreScale,
    };
    constexpr int maxBikeStressScore{ std::numeric_limits<uintType>::max () };
    if (bikeStressScoreLow > maxBikeStressScore
        || bikeStressScoreHigh > maxBikeStressScore)
      {
        return std::unexpected (std::string (msgTooExtreme));
      }
    m_normalized = { normalizedLow, normalizedHigh };
    m_bikeStressScore
        = { static_cast<uintType> (std::round (bikeStressScoreLow)),
            static_cast<uintType> (std::round (bikeStressScoreHigh)) };
    m_bikeIntensity = { static_cast<double> (bikeIntensityLow),
                        static_cast<double> (bikeIntensityHigh) };
    return {};
  }

  void invalidateStats ()
  {
    m_normalized = std::nullopt;
    m_bikeStressScore = std::nullopt;
    m_bikeIntensity = std::nullopt;
  }

private:
  static constexpr uint16_t maxWatts{ 2000 };
  static constexpr uint32_t maxDuration{ 10 * secInHour };
  static constexpr uint16_t minPercent{ 10 };
  std::string m_workoutName;
  std::string m_notes;
  Intervals m_intervals;
  mutable std::ranges::join_view<std::ranges::ref_view<const Intervals>>
      m_intervalView{
        std::ranges::views::join (
            std::ranges::ref_view<const Intervals>{ m_intervals }),
      };
  std::optional<StatsPair> m_normalized;
  std::optional<StatsPair> m_bikeStressScore;
  std::optional<BikeIntensityPair> m_bikeIntensity;
};

EXPORT_TEST [[nodiscard]] WorkoutReturn
readFile (FileHandlerC auto &&fileHandler)
{
  // Executes the checkFile function on the fileHandler. If sucessfull
  // continue with getWorkoutName and getWorkoutNotes. Call setIntervals with
  // fileHandler.getIntervals which collects all intervals from the file. If
  // any of the failible functions return an error, the error message is
  // returned. Otherwise it will be Workout with the data from the file.
  return fileHandler.checkFile ()
      .and_then ([&fileHandler] { return fileHandler.readFile (); })
      .transform (
          [&fileHandler]
            {
              Workout workout{
                fileHandler.getWorkoutName (),
                fileHandler.getWorkoutNotes (),
              };
              workout.setIntervals (fileHandler.getIntervals ());
              return workout;
            });
}

export [[nodiscard]] WorkoutReturn openFile (const std::filesystem::path &file)
{
  return getFileType (file).and_then (
      [&file] (auto fileType)
        {
          using namespace fitFiles;
          using namespace textFiles;
          using namespace planFiles;
          using namespace ergFiles;
          using namespace mrcFiles;
          switch (fileType)
            {
            case FileType::Fit: return readFile (FitHandler (file));
            case FileType::Plan: return readFile (PlanHandler (file));
            case FileType::Erg: return readFile (ErgHandler (file));
            case FileType::Mrc: return readFile (MrcHandler (file));
            }
        });
}

} // namespace Workouts