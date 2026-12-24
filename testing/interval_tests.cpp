#include <climits>
#include <gtest/gtest.h>

import std;
import interval;
import intensity;
import common;
import fitmodule;

using namespace Workouts;

class IntervalTest : public ::testing::Test
{
protected:
  static constexpr const uint16_t ftp{ 300 };
  static constexpr const uint16_t powerLow{ 200 };
  static constexpr const uint16_t powerLow2{ 220 };
  static constexpr const uint16_t powerHigh{ 250 };
  static constexpr const uint16_t powerHigh2{ 400 };
  static constexpr const std::chrono::seconds duration{ 300 };
  static constexpr const std::chrono::seconds duration2{ 400 };
  std::unique_ptr<Interval> m_interval = std::make_unique<Interval> (
      Intensity{ IntensityPair{ powerLow, powerHigh }, IntensityUnit::Watts },
      duration);
};

TEST_F (IntervalTest, CopyCstrTest)
{
  Interval intervalCopy{ *m_interval };
  EXPECT_EQ (m_interval->getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (m_interval->getIntensity ().getWatts (),
             intervalCopy.getIntensity ().getWatts ());
  EXPECT_EQ (m_interval->getDuration (), intervalCopy.getDuration ());
}

TEST_F (IntervalTest, CopyOpTest)
{
  Interval intervalCopy;
  intervalCopy = *m_interval;
  EXPECT_EQ (m_interval->getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (m_interval->getIntensity ().getWatts (),
             intervalCopy.getIntensity ().getWatts ());
  EXPECT_EQ (m_interval->getDuration (), intervalCopy.getDuration ());
}

TEST_F (IntervalTest, IteratorSeqTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  auto it{ m_interval->begin () };
  EXPECT_EQ (*it->getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (it->getDuration (), duration);
  ++it;
  EXPECT_EQ (*it->getIntensity ().getWatts (), powerLow2);
  EXPECT_EQ (it->getDuration (), duration2);
  it++;
}

TEST_F (IntervalTest, IteratorCountTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  constexpr const int repeats{ 2 };
  constexpr const int intervals{ 2 };

  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  int repeated{};
  for (const auto &it : *m_interval)
    {
      ++repeated;
      if (repeated > 4)
        {
          FAIL () << "Endless loop!";
        }
    }
  EXPECT_EQ (repeated, repeats * intervals);
}

TEST_F (IntervalTest, IteratorNoThrowFirstParentTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  auto it{ m_interval->begin () };
  // it points to parent
  EXPECT_NO_THROW (it->getDuration ());
}

TEST_F (IntervalTest, IteratorNoThrowFirstSubIntervalTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  auto it{ m_interval->begin () };
  ++it;
  // now it points to subInterval
  EXPECT_NO_THROW (it->getDuration ());
}

TEST_F (IntervalTest, IteratorNoThrowSecondParentTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  auto it{ m_interval->begin () };
  // increment to next sequence: second repeat starts at parent
  ++it;
  ++it;
  EXPECT_NO_THROW (it->getDuration ());
}

TEST_F (IntervalTest, IteratorNoThrowSecondSubIntervalTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  auto it{ m_interval->begin () };
  // second repeat sequence: subInterval
  ++it;
  ++it;
  ++it;
  EXPECT_NO_THROW (it->getDuration ());
}

TEST_F (IntervalTest, IteratorLoopTerminationTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  constexpr const int repeats{ 2 };
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  auto it{ m_interval->begin () };
  int index{ 1 };
  for (; index <= repeats; ++index)
    {
      // increment to next sequence
      ++it;
      ++it;
    }
  EXPECT_EQ (index, repeats + 1);
}

TEST_F (IntervalTest, IteratorThrowOutOfRangeTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ powerLow2, IntensityUnit::Watts }, duration2 });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  auto it{ m_interval->begin () };
  // Advance through the whole repeat sequence
  ++it;
  ++it;
  ++it;
  ++it;
  // Now we are out of range
  EXPECT_THROW (it->getDuration (), std::out_of_range);
}

TEST_F (IntervalTest, operatorEqualTest)
{
  Interval equal{ *m_interval };
  EXPECT_TRUE (equal == *m_interval);

  Interval notEqual{
    Interval{
        Intensity{ IntensityPair{ powerLow, powerLow }, IntensityUnit::Watts },
        duration },
  };
  EXPECT_FALSE (notEqual == *m_interval);
}

TEST_F (IntervalTest, IteratorLevel2Test)
{
  m_interval->addSubInterval (Interval{ Intensity{ 1, IntensityUnit::Watts },
                                        std::chrono::seconds (1) });
  m_interval->addSubInterval (Interval{ Intensity{ 2, IntensityUnit::Watts },
                                        std::chrono::seconds (2) });
  // Sequence has to be (-1, 0)
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 1 });
  // Sequence (1, -1, 0, 1)
  m_interval->addRepeat (Repeat{ .begin = 1, .end = 1, .times = 2 });
  EXPECT_EQ (m_interval->count (), 6);
  auto intervalIt{ m_interval->begin () };

  // First repeat, 1 x from parent to subInterval 1
  // parent Interval
  EXPECT_NO_THROW (intervalIt->getIntensity ());
  EXPECT_EQ (*intervalIt->getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (intervalIt->getDuration ().count (), duration.count ());

  // subInterval 1
  ++intervalIt;
  EXPECT_NO_THROW (intervalIt->getIntensity ());
  EXPECT_EQ (*intervalIt->getIntensity ().getWatts (), 1);
  EXPECT_EQ (intervalIt->getDuration ().count (), 1);

  // Second repeat: first repeat sequence and then parent to subInterval 2
  // subInterval 2
  ++intervalIt;
  EXPECT_NO_THROW (intervalIt->getIntensity ());
  EXPECT_EQ (*intervalIt->getIntensity ().getWatts (), 2);
  EXPECT_EQ (intervalIt->getDuration ().count (), 2);

  // parent
  ++intervalIt;
  EXPECT_NO_THROW (intervalIt->getIntensity ());
  EXPECT_EQ (*intervalIt->getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (intervalIt->getDuration ().count (), duration.count ());

  // subInterval 1
  ++intervalIt;
  EXPECT_NO_THROW (intervalIt->getIntensity ());
  EXPECT_EQ (*intervalIt->getIntensity ().getWatts (), 1);
  EXPECT_EQ (intervalIt->getDuration ().count (), 1);

  // subInterval 2
  ++intervalIt;
  EXPECT_NO_THROW (intervalIt->getIntensity ());
  EXPECT_EQ (*intervalIt->getIntensity ().getWatts (), 2);
  EXPECT_EQ (intervalIt->getDuration ().count (), 2);

  // Sentinel
  ++intervalIt;
  EXPECT_EQ (intervalIt, m_interval->end ());
  EXPECT_THROW (intervalIt->getIntensity (), std::out_of_range);
}

TEST_F (IntervalTest, RandomAccessIteratorTest)
{
  m_interval->addSubInterval (Interval{ Intensity{ 1, IntensityUnit::Watts },
                                        std::chrono::seconds (1) });
  m_interval->addSubInterval (Interval{ Intensity{ 2, IntensityUnit::Watts },
                                        std::chrono::seconds (2) });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 2 });
  m_interval->addRepeat (Repeat{ .begin = 1, .end = 1, .times = 2 });

  // Total count is 10: [-1, 0, -1, 0, 1, -1, 0, -1, 0, 1]
  ASSERT_EQ (m_interval->count (), 10);

  // subInterval.at() tests
  auto it = m_interval->begin ();
  // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
  EXPECT_EQ (*it[0].getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (*it[1].getIntensity ().getWatts (), 1);
  EXPECT_EQ (*it[2].getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (*it[3].getIntensity ().getWatts (), 1);
  EXPECT_EQ (*it[4].getIntensity ().getWatts (), 2);
  EXPECT_EQ (*it[5].getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (*it[6].getIntensity ().getWatts (), 1);
  EXPECT_EQ (*it[7].getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (*it[8].getIntensity ().getWatts (), 1);
  EXPECT_EQ (*it[9].getIntensity ().getWatts (), 2);
  // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
  // subIntervalAt delegation
  EXPECT_EQ (*m_interval->subIntervalAt (0).getIntensity ().getWatts (),
             powerLow);
  EXPECT_EQ (*m_interval->subIntervalAt (4).getIntensity ().getWatts (), 2);
  EXPECT_EQ (*m_interval->subIntervalAt (9).getIntensity ().getWatts (), 2);
  EXPECT_THROW (m_interval->subIntervalAt (10), std::out_of_range);

  // Arithmetic: operator+, operator-
  auto it4 = it + 4;
  EXPECT_EQ (it4 - it, 4);
  EXPECT_EQ (it - it4, -4);
  // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
  EXPECT_EQ (*it4[0].getIntensity ().getWatts (), 2);

  auto it4_copy = 4 + it;
  EXPECT_EQ (it4, it4_copy);

  auto itBack = it4 - 2;
  EXPECT_EQ (itBack - it, 2);
  EXPECT_EQ (*itBack->getIntensity ().getWatts (), powerLow);

  // Decrement operators
  --it4;
  // Now it points to [3]
  EXPECT_EQ (*it4->getIntensity ().getWatts (), 1);
  it4--;
  // Now to [2]
  EXPECT_EQ (*it4->getIntensity ().getWatts (), powerLow);

  // Compound assignment
  it += 4;
  // This checks [4]
  EXPECT_EQ (*it->getIntensity ().getWatts (), 2);
  // [2]
  it -= 2;
  EXPECT_EQ (*it->getIntensity ().getWatts (), powerLow);

  // Comparisons
  auto itStart = m_interval->begin ();
  auto itEnd = m_interval->end ();
  EXPECT_LT (itStart, itEnd);
  EXPECT_LE (itStart, itStart);
  EXPECT_GT (itEnd, itStart);
  EXPECT_GE (itEnd, itEnd);
  EXPECT_EQ (itEnd - itStart, 10);

  // Standard ranges algorithm compatibility
  EXPECT_EQ (std::ranges::distance (m_interval->begin (), m_interval->end ()),
             10);

  // Const iteration with cbegin, cend, and const Interval
  const auto &constInterval = *m_interval;
  const auto cIt = constInterval.begin ();
  const auto cItEnd = constInterval.end ();
  EXPECT_EQ (cItEnd - cIt, 10);
  // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
  EXPECT_EQ (cIt[0].getDuration (), duration);
  EXPECT_EQ (cIt[1].getDuration (), std::chrono::seconds (1));
  EXPECT_EQ (cIt[2].getDuration (), duration);
  EXPECT_EQ (cIt[3].getDuration (), std::chrono::seconds (1));
  EXPECT_EQ (cIt[4].getDuration (), std::chrono::seconds (2));
  EXPECT_EQ (cIt[5].getDuration (), duration);
  EXPECT_EQ (cIt[6].getDuration (), std::chrono::seconds (1));
  EXPECT_EQ (cIt[7].getDuration (), duration);
  EXPECT_EQ (cIt[8].getDuration (), std::chrono::seconds (1));
  EXPECT_EQ (cIt[9].getDuration (), std::chrono::seconds (2));
  // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

  // const subIntervalAt
  EXPECT_EQ (constInterval.subIntervalAt (0).getDuration (), duration);
  EXPECT_EQ (constInterval.subIntervalAt (4).getDuration (),
             std::chrono::seconds (2));
  EXPECT_EQ (constInterval.subIntervalAt (9).getDuration (),
             std::chrono::seconds (2));

  // Conversion from non-const to const iterator
  const Interval::IntervalIterator cItFromNonConst = itStart;
  EXPECT_EQ (cItFromNonConst, cIt);
  EXPECT_EQ (cItEnd - itStart, 10);
  EXPECT_EQ (itStart - cItEnd, -10);
  EXPECT_TRUE (itStart == cIt);
}

TEST_F (IntervalTest, addRepeatThrowTests)
{
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 1 }),
      std::runtime_error);
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = 0, .end = 0, .times = 1 }),
      std::runtime_error);
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = -2, .end = -1, .times = 1 }),
      std::runtime_error);
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = 1, .end = 0, .times = 1 }),
      std::runtime_error);
  m_interval->addSubInterval (Interval{ Intensity{ 1, IntensityUnit::Watts },
                                        std::chrono::seconds (1) });
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = -1, .end = 1, .times = 1 }),
      std::runtime_error);
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 0 }),
      std::runtime_error);
  EXPECT_THROW (
      m_interval->addRepeat (Repeat{ .begin = 0, .end = -2, .times = 1 }),
      std::runtime_error);
}

TEST_F (IntervalTest, removeRepeatTests)
{
  m_interval->addSubInterval (Interval{ Intensity{ 1, IntensityUnit::Watts },
                                        std::chrono::seconds (1) });
  m_interval->addRepeat (Repeat{ .begin = -1, .end = 0, .times = 1 });
  EXPECT_THROW (m_interval->removeRepeat (-1), std::runtime_error);
  EXPECT_THROW (m_interval->removeRepeat (1), std::runtime_error);
  EXPECT_NO_THROW (m_interval->removeRepeat (0));
  EXPECT_THROW (m_interval->removeRepeat (0), std::runtime_error);
}

TEST_F (IntervalTest, NoRepeatTest)
{
  EXPECT_EQ (m_interval->count (), 1);
  EXPECT_EQ (*m_interval->begin ()->getIntensity ().getWatts (), powerLow);
  EXPECT_EQ (m_interval->begin ()->getDuration ().count (), duration.count ());
  m_interval->addSubInterval (Interval{ Intensity{ 1, IntensityUnit::Watts },
                                        std::chrono::seconds (1) });
  EXPECT_EQ (m_interval->count (), 2);
  auto subIntervalIt{ m_interval->begin () };
  ++subIntervalIt;
  EXPECT_EQ (*subIntervalIt->getIntensity ().getWatts (), 1);
  EXPECT_EQ (subIntervalIt->getDuration ().count (), 1);
}

TEST_F (IntervalTest, RemoveSubIntervalInitialStateTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ 1, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 2, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 3, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 4, IntensityUnit::Watts }, duration });
  EXPECT_EQ (m_interval->count (), 5);
  EXPECT_EQ (*m_interval->subIntervalAt (0).getIntensity ().getWatts (),
             powerLow);
  EXPECT_EQ (*m_interval->subIntervalAt (1).getIntensity ().getWatts (), 1);
  EXPECT_EQ (*m_interval->subIntervalAt (2).getIntensity ().getWatts (), 2);
  EXPECT_EQ (*m_interval->subIntervalAt (3).getIntensity ().getWatts (), 3);
  EXPECT_EQ (*m_interval->subIntervalAt (4).getIntensity ().getWatts (), 4);
}

TEST_F (IntervalTest, RemoveFirstSubIntervalTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ 1, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 2, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 3, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 4, IntensityUnit::Watts }, duration });
  // Remove first
  if (auto retVal{ m_interval->removeSubInterval (0) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  EXPECT_EQ (*m_interval->subIntervalAt (0).getIntensity ().getWatts (),
             powerLow);
  EXPECT_EQ (*m_interval->subIntervalAt (1).getIntensity ().getWatts (), 2);
  EXPECT_EQ (*m_interval->subIntervalAt (2).getIntensity ().getWatts (), 3);
  EXPECT_EQ (*m_interval->subIntervalAt (3).getIntensity ().getWatts (), 4);
}

TEST_F (IntervalTest, RemoveMiddleSubIntervalTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ 1, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 2, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 3, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 4, IntensityUnit::Watts }, duration });
  // Remove first to reach the state before the middle removal
  if (auto retVal{ m_interval->removeSubInterval (0) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  // Remove middle
  if (auto retVal{ m_interval->removeSubInterval (1) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  EXPECT_EQ (*m_interval->subIntervalAt (0).getIntensity ().getWatts (),
             powerLow);
  EXPECT_EQ (*m_interval->subIntervalAt (1).getIntensity ().getWatts (), 2);
  EXPECT_EQ (*m_interval->subIntervalAt (2).getIntensity ().getWatts (), 4);
}

TEST_F (IntervalTest, RemoveLastSubIntervalTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ 1, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 2, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 3, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 4, IntensityUnit::Watts }, duration });
  // Remove first and middle to reach the state before the last removal
  if (auto retVal{ m_interval->removeSubInterval (0) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_interval->removeSubInterval (1) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  // Remove last
  if (auto retVal{ m_interval->removeSubInterval (1) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  EXPECT_EQ (*m_interval->subIntervalAt (0).getIntensity ().getWatts (),
             powerLow);
  EXPECT_EQ (*m_interval->subIntervalAt (1).getIntensity ().getWatts (), 2);
}

TEST_F (IntervalTest, RemoveRemainingSubIntervalsTest)
{
  m_interval->addSubInterval (
      Interval{ Intensity{ 1, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 2, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 3, IntensityUnit::Watts }, duration });
  m_interval->addSubInterval (
      Interval{ Intensity{ 4, IntensityUnit::Watts }, duration });
  // Remove first, middle and last to reach the state before the final one
  if (auto retVal{ m_interval->removeSubInterval (0) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_interval->removeSubInterval (1) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_interval->removeSubInterval (1) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  // Remove remaining
  if (auto retVal{ m_interval->removeSubInterval (0) }; !retVal)
    {
      FAIL () << retVal.error ();
    }
  EXPECT_EQ (m_interval->count (), 1);
  EXPECT_EQ (*m_interval->subIntervalAt (0).getIntensity ().getWatts (),
             powerLow);
}

TEST_F (IntervalTest, RemoveMissingSubIntervalTest)
{
  auto retVal{ m_interval->removeSubInterval (LONG_MAX) };
  EXPECT_FALSE (retVal);
}