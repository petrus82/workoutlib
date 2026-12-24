#include <gtest/gtest.h>

import std;
import intensity;
import fitmodule;
import common;
import trainingdatawriter;

using namespace Workouts;

class IntensityTest : public ::testing::Test
{
protected:
  // Athlete parameters applied by SetUp()
  static constexpr const uint16_t ftp{ 300 };
  static constexpr const uint8_t maxHeartRate{ 200 };

  // Power
  static constexpr const uint16_t powerLow{ 162 };
  static constexpr const uint16_t powerHigh{ 228 };
  static constexpr const uint16_t zero{ 0 };
  static constexpr const uint16_t relPowLow{
    54,
  }; // 162 = 54% of 300, upper edge of P1
  static constexpr const PWZ pwzLow{ PWZ::P1 };

  static constexpr const uint16_t relPowHigh{ 76 }; // 225 = 75% of 300, lower
                                                    // edge of P3
  static constexpr const PWZ pwzHigh{ PWZ::P3 };

  static constexpr const uint16_t highRelPower{ 250 }; // 250% FTP = P7
  static constexpr const PWZ powerZone{ PWZ::P4 };
  static constexpr const IntensityPair powerPair{ powerLow, powerHigh };

  // Heart Rate
  static constexpr const uint8_t hrLow{ 162 };
  static constexpr const uint8_t hrHigh{ 180 };
  static constexpr const uint8_t lowRelHR{ 81 };
  static constexpr const uint8_t highRelHR{ 90 };
  static constexpr const HRZ heartRateZone{ HRZ::H4 };
  static constexpr const IntensityPair hrPair{ hrLow, hrHigh };

  // PercentMaxHR boundary pairs of the heart rate zones H1..H5
  static constexpr const IntensityPair hrZone1Bounds{ 50, 60 };
  static constexpr const IntensityPair hrZone2Bounds{ 61, 70 };
  static constexpr const IntensityPair hrZone3Bounds{ 71, 80 };
  static constexpr const IntensityPair hrZone4Bounds{ 81, 90 };
  static constexpr const IntensityPair hrZone5Bounds{ 91, 100 };

  // TEST_F bodies are compiled inside classes derived from this fixture,
  // so fixture members must stay protected.
  // NOLINTNEXTLINE(cppcoreguidelines-non-private-member-variables-in-classes)
  std::unique_ptr<Intensity> m_intensity;

  void SetUp () override
  {
    setFtp (ftp);
    setMaxHeartRate (maxHeartRate);
  }
};

TEST_F (IntensityTest, PowerTests)
{
  m_intensity = std::make_unique<Intensity> (powerLow, IntensityUnit::Watts,
                                             Level::Low);
  EXPECT_EQ (m_intensity->getTarget (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getTarget (Level::High), powerLow);
  EXPECT_EQ (m_intensity->getUnitStr (), "watts");
  EXPECT_EQ (m_intensity->getType (), IntensityUnit::Watts);
  EXPECT_EQ (m_intensity->getTarget (), powerLow);
}

TEST_F (IntensityTest, PowerSetTargetTests)
{
  m_intensity = std::make_unique<Intensity> ();
  m_intensity->setTarget (powerLow, IntensityUnit::Watts, Level::Low);
  m_intensity->setTarget (powerHigh, IntensityUnit::Watts, Level::High);
  EXPECT_EQ (m_intensity->getTarget (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getTarget (Level::High), powerHigh);
}

TEST_F (IntensityTest, PowerSetTargetPairTests)
{
  m_intensity = std::make_unique<Intensity> ();
  m_intensity->setTarget (powerPair);
  EXPECT_EQ (m_intensity->getTarget (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getTarget (Level::High), powerHigh);
}

// getWatts() tests
TEST_F (IntensityTest, WattsUnitTests)
{
  m_intensity = std::make_unique<Intensity> (powerPair, IntensityUnit::Watts);
  EXPECT_EQ (m_intensity->getWatts (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getWatts (Level::High), powerHigh);
}

TEST_F (IntensityTest, Percent2WattsTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ relPowLow, relPowHigh }, IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getWatts (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getWatts (Level::High), powerHigh);
}

TEST_F (IntensityTest, PowerZoneUnitTests)
{
  // Intensity with PowerZone 4
  constexpr PWZ powerZone{ PWZ::P4 };
  constexpr uint16_t wattsLow{ 273 };  // Lower bound of P4 = 91% of 300
  constexpr uint16_t wattsHigh{ 315 }; // Upper bound of P4 = 105% of 300

  m_intensity
      = std::make_unique<Intensity> (powerZone, IntensityUnit::PowerZone);
  EXPECT_EQ (m_intensity->getWatts (Level::Low), wattsLow);
  EXPECT_EQ (m_intensity->getWatts (Level::High), wattsHigh);
}

// getPercentFTP() tests
TEST_F (IntensityTest, PercentFTPTests)
{
  m_intensity
      = std::make_unique<Intensity> (powerPair, IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPercentFTP (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getPercentFTP (Level::High), powerHigh);
}

TEST_F (IntensityTest, PercentFTP2WattsTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ relPowLow, relPowHigh }, IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getWatts (Level::Low), powerLow);
  EXPECT_EQ (m_intensity->getWatts (Level::High), powerHigh);
}

TEST_F (IntensityTest, AbsoluteFromPercentFTPTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ powerLow, powerHigh }, IntensityUnit::Watts);
  EXPECT_EQ (m_intensity->getPercentFTP (Level::Low), relPowLow);
  EXPECT_EQ (m_intensity->getPercentFTP (Level::High), relPowHigh);
}

TEST_F (IntensityTest, PercentFTPFailTest)
{
  setFtp (0);
  m_intensity = std::make_unique<Intensity> ();
  auto retVal{ m_intensity->getPercentFTP (Level::Low) };
  EXPECT_FALSE (retVal.has_value ());
}

TEST_F (IntensityTest, PowerZone2PercentFTPTests)
{
  m_intensity = std::make_unique<Intensity> (powerZone);
  EXPECT_EQ (m_intensity->getPercentFTP (Level::Low), pwZone.Z4.first);
  EXPECT_EQ (m_intensity->getPercentFTP (Level::High), pwZone.Z4.second);
}

TEST_F (IntensityTest, PowerZoneAbsoluteTests)
{
  m_intensity = std::make_unique<Intensity> (powerPair, IntensityUnit::Watts);
  EXPECT_TRUE (m_intensity->getPowerZone (Level::Low).has_value ());
  EXPECT_EQ (*m_intensity->getPowerZone (Level::Low), pwzLow);
  EXPECT_EQ (*m_intensity->getPowerZone (Level::High), pwzHigh);
}

TEST_F (IntensityTest, PowerZoneFromPercentFTPTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ zero, highRelPower }, IntensityUnit::PercentFTP);
  auto retVal{ m_intensity->getPowerZone (Level::Low) };
  EXPECT_EQ (*retVal, PWZ::P1);
  retVal = m_intensity->getPowerZone (Level::High);
  EXPECT_EQ (*retVal, PWZ::P7);

  // Check Zone values
  m_intensity->setTarget (PWZ::P4, IntensityUnit::PowerZone, Level::Low);
  m_intensity->setTarget (PWZ::P4, IntensityUnit::PowerZone, Level::High);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P4);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P4);

  // Check absolute Values to Zones
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ powerLow, powerHigh }, IntensityUnit::Watts);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), pwzLow);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), pwzHigh);
}

TEST_F (IntensityTest, PowerZoneBoundaryTests)
{
  // P1
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ 0, pwZone.Z1.second }, IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P1);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P1);

  // P2
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ pwZone.Z2.first, pwZone.Z2.second },
      IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P2);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P2);

  // P3
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ pwZone.Z3.first, pwZone.Z3.second },
      IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P3);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P3);

  // P4
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ pwZone.Z4.first, pwZone.Z4.second },
      IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P4);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P4);

  // P5
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ pwZone.Z5.first, pwZone.Z5.second },
      IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P5);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P5);

  // P6
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ pwZone.Z6.first, pwZone.Z6.second },
      IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P6);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P6);

  // P7
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ pwZone.Z7.first, pwZone.Z7.second },
      IntensityUnit::PercentFTP);
  EXPECT_EQ (m_intensity->getPowerZone (Level::Low), PWZ::P7);
  EXPECT_EQ (m_intensity->getPowerZone (Level::High), PWZ::P7);
}

TEST_F (IntensityTest, HeartRateTests)
{
  m_intensity = std::make_unique<Intensity> (
      hrLow, IntensityUnit::HeartRateBPM, Level::Low);
  EXPECT_EQ (m_intensity->getTarget (Level::Low), hrLow);
  EXPECT_EQ (m_intensity->getTarget (Level::High), hrLow);
  EXPECT_EQ (m_intensity->getUnitStr (), "bpm");
  EXPECT_EQ (m_intensity->getType (), IntensityUnit::HeartRateBPM);
  EXPECT_EQ (m_intensity->getTarget (), hrLow);
}

TEST_F (IntensityTest, HeartRateSetTargetTests)
{
  m_intensity = std::make_unique<Intensity> ();
  m_intensity->setTarget (hrLow, IntensityUnit::HeartRateBPM, Level::Low);
  m_intensity->setTarget (hrHigh, IntensityUnit::HeartRateBPM, Level::High);
  EXPECT_EQ (m_intensity->getTarget (Level::Low), hrLow);
  EXPECT_EQ (m_intensity->getTarget (Level::High), hrHigh);
}

TEST_F (IntensityTest, HeartRateSetTargetPairTests)
{
  m_intensity = std::make_unique<Intensity> ();
  m_intensity->setTarget (hrPair);
  EXPECT_EQ (m_intensity->getTarget (Level::Low), hrLow);
  EXPECT_EQ (m_intensity->getTarget (Level::High), hrHigh);
}

TEST_F (IntensityTest, GetHeartRateBPMTests)
{
  m_intensity
      = std::make_unique<Intensity> (hrPair, IntensityUnit::HeartRateBPM);
  EXPECT_EQ (m_intensity->getHeartRateBPM (Level::Low), hrLow);
  EXPECT_EQ (m_intensity->getHeartRateBPM (Level::High), hrHigh);
}

TEST_F (IntensityTest, GetHRPercentMaxHRTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ lowRelHR, highRelHR }, IntensityUnit::PercentMaxHR);
  EXPECT_EQ (*m_intensity->getHeartRateBPM (Level::Low), hrLow);
  EXPECT_EQ (*m_intensity->getHeartRateBPM (Level::High), hrHigh);
}

TEST_F (IntensityTest, GetHeartRateZoneTests)
{
  m_intensity = std::make_unique<Intensity> (heartRateZone,
                                             IntensityUnit::HeartRateZone);
  if (auto retVal{ m_intensity->getHeartRateBPM (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, hrLow);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateBPM (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, hrHigh);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, GetPercentMaxHRTests)
{
  m_intensity
      = std::make_unique<Intensity> (hrPair, IntensityUnit::HeartRateBPM);
  if (auto retVal{ m_intensity->getPercentMaxHR (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, lowRelHR);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getPercentMaxHR (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, highRelHR);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, GetPercentHRFromZoneTests)
{
  m_intensity = std::make_unique<Intensity> (heartRateZone,
                                             IntensityUnit::HeartRateZone);
  if (auto retVal{ m_intensity->getPercentMaxHR (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, lowRelHR);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getPercentMaxHR (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, highRelHR);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, PercentHRFailTest)
{
  m_intensity = std::make_unique<Intensity> ();
  auto retVal{ m_intensity->getPercentMaxHR (Level::Low) };
  EXPECT_FALSE (retVal.has_value ());
}

TEST_F (IntensityTest, HRZone2PercentMaxHRTests)
{
  m_intensity = std::make_unique<Intensity> (heartRateZone,
                                             IntensityUnit::HeartRateZone);
  if (auto retVal{ m_intensity->getPercentMaxHR (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, hrZone.Z4.first);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getPercentMaxHR (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, hrZone.Z4.second);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneAbsoluteTests)
{
  m_intensity
      = std::make_unique<Intensity> (hrPair, IntensityUnit::HeartRateBPM);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneFromPercentMaxHRTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ lowRelHR, highRelHR }, IntensityUnit::PercentMaxHR);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneSetTargetTests)
{
  m_intensity = std::make_unique<Intensity> (
      IntensityPair{ lowRelHR, highRelHR }, IntensityUnit::PercentMaxHR);
  // Check Zone values
  m_intensity->setTarget (HRZ::H3, IntensityUnit::HeartRateZone, Level::Low);
  m_intensity->setTarget (HRZ::H3, IntensityUnit::HeartRateZone, Level::High);
  EXPECT_EQ (m_intensity->getHeartRateZone (Level::Low), HRZ::H3);
  EXPECT_EQ (m_intensity->getHeartRateZone (Level::High), HRZ::H3);
}

TEST_F (IntensityTest, HRZoneFromHeartRateBPMTests)
{
  // Check absolute Values to Zones
  m_intensity = std::make_unique<Intensity> (IntensityPair{ hrLow, hrHigh },
                                             IntensityUnit::HeartRateBPM);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneH1BoundaryTests)
{
  m_intensity = std::make_unique<Intensity> (hrZone1Bounds,
                                             IntensityUnit::PercentMaxHR);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H1);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H1);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneH2BoundaryTests)
{
  m_intensity = std::make_unique<Intensity> (hrZone2Bounds,
                                             IntensityUnit::PercentMaxHR);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H2);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H2);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneH3BoundaryTests)
{
  m_intensity = std::make_unique<Intensity> (hrZone3Bounds,
                                             IntensityUnit::PercentMaxHR);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H3);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H3);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneH4BoundaryTests)
{
  m_intensity = std::make_unique<Intensity> (hrZone4Bounds,
                                             IntensityUnit::PercentMaxHR);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H4);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST_F (IntensityTest, HRZoneH5BoundaryTests)
{
  m_intensity = std::make_unique<Intensity> (hrZone5Bounds,
                                             IntensityUnit::PercentMaxHR);
  if (auto retVal{ m_intensity->getHeartRateZone (Level::Low) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H5);
    }
  else
    {
      FAIL () << retVal.error ();
    }
  if (auto retVal{ m_intensity->getHeartRateZone (Level::High) }; retVal)
    {
      EXPECT_EQ (*retVal, HRZ::H5);
    }
  else
    {
      FAIL () << retVal.error ();
    }
}

TEST (EqualTests, IntensityEqualTest)
{
  Intensity ref{ IntensityPair{ 1, 1 }, IntensityUnit::Watts };
  Intensity eq{ ref };
  Intensity neqIntensity{ IntensityPair{ 1, 2 }, IntensityUnit::Watts };
  Intensity neqUnits{ IntensityPair{ 1, 1 }, IntensityUnit::PercentFTP };
  EXPECT_TRUE (ref == eq);
  EXPECT_FALSE (ref == neqIntensity);
  EXPECT_FALSE (ref == neqUnits);
}