#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <curlpp/Easy.hpp>
#include <curlpp/Options.hpp>
#include <curlpp/cURLpp.hpp>

#include "CoordGeodetic.h"
#include "DateTime.h"
#include "Eci.h"
#include "SGP4.h"
#include "Tle.h"
#include "Util.h"

#include "Vector.h"
#include "api/v4/sat.pb.h"
#include "parse_tle.h"
#include "utils.h"

static const unsigned int TLE1_COL_NORADNUM = 2;
static const unsigned int TLE1_LEN_NORADNUM = 5;

static const unsigned int TLE1_LEN_INTLDESC_A = 2;
static const unsigned int TLE1_LEN_INTLDESC_B = 3;
static const unsigned int TLE1_LEN_INTLDESC_C = 3;

static const unsigned int TLE1_COL_EPOCH_A = 18;
static const unsigned int TLE1_LEN_EPOCH_A = 2;
static const unsigned int TLE1_COL_EPOCH_B = 20;
static const unsigned int TLE1_LEN_EPOCH_B = 12;

static const unsigned int TLE1_COL_EPHEMTYPE = 62;
static const unsigned int TLE1_LEN_EPHEMTYPE = 1;
static const unsigned int TLE1_COL_ELNUM = 64;
static const unsigned int TLE1_LEN_ELNUM = 4;

std::string get_tle(int catnr) {
    try {
        // What the previous example done there was simply
        // to create a curlpp::Easy class, which is the basic
        // object in cURLpp, and then set the Url option.
        // curlpp::options classes are the primitives that allow to specify
        // values to the requests.
        curlpp::Easy myRequest;

        const std::string url =
            "https://celestrak.org/NORAD/elements/gp.php?CATNR=" +
            std::to_string(catnr) + "&FORMAT=TLE";

        curlpp::options::Url myUrl(url);
        myRequest.setOpt(myUrl);
        myRequest.setOpt(curlpp::options::ConnectTimeout(5));
        myRequest.setOpt(curlpp::options::Timeout(5));

        // If we wanted to put the content of the URL within a string stream
        // (or any type of std::ostream, for that matter), like the first
        // example, we would use the WriteStream option like this:
        std::ostringstream os;
        curlpp::options::WriteStream ws(&os);
        myRequest.setOpt(ws);

        myRequest.perform();

        // There is some shortcut within curlpp that allow you to write shorter
        // code like this: os << myRequest;

        // That would do exactly what the previous code was doing.

        return os.str();
    } catch (const curlpp::RuntimeError &e) {
        throw std::runtime_error(std::string("curlpp runtime error: ") +
                                 e.what());
    } catch (const curlpp::LogicError &e) {
        throw std::runtime_error(std::string("curlpp logic error: ") +
                                 e.what());
    }
}

inline void fill_StateVector(const libsgp4::Eci &eci, orbit::StateVector *out) {
    const libsgp4::Vector pos = eci.Position();

    orbit::Vector3 *position = out->mutable_position();
    position->set_x(pos.x);
    position->set_y(pos.y);
    position->set_z(pos.z);

    const libsgp4::Vector vel = eci.Velocity();

    orbit::Vector3 *velocity = out->mutable_velocity();
    velocity->set_x(vel.x);
    velocity->set_y(vel.y);
    velocity->set_z(vel.z);

    out->set_frame(orbit::REFERENCE_FRAME_ECI);
}

inline void fill_GeodeticPosition(const libsgp4::Eci &eci,
                                  orbit::GeodeticPosition *out) {
    const libsgp4::CoordGeodetic geo = eci.ToGeodetic();

    out->set_latitude_deg(libsgp4::Util::RadiansToDegrees(geo.latitude));
    out->set_longitude_deg(libsgp4::Util::RadiansToDegrees(geo.longitude));
    out->set_altitude_km(geo.altitude);
}

orbit::Classification to_Classification(char c) {
    switch (c) {
    case 'U':
        return orbit::Classification::CLASSIFICATION_UNCLASSIFIED;
    case 'C':
        return orbit::Classification::CLASSIFICATION_CLASSIFIED;
    case 'S':
        return orbit::Classification::CLASSIFICATION_SECRET;
    default:
        return orbit::Classification::CLASSIFICATION_UNSPECIFIED;
    }
}

void parse_tle(const std::string &body, orbit::GetPropagationResponse *reply) {
    // libsgp4::DateTime utc(2026, 1, 2, 0, 0, 0.0);
    for (const auto &tlestruct : parser::parse_3le_direct(body)) {
        libsgp4::Tle tle(std::string{tlestruct.name},
                         std::string{tlestruct.line1},
                         std::string{tlestruct.line2});

        orbit::Tle *ps_tle = reply->mutable_tle();
        ps_tle->set_satellite_name(tle.Name());
        ps_tle->set_satellite_number(tle.NoradNumber());
        ps_tle->set_raw_line1(tle.Line1());
        ps_tle->set_raw_line2(tle.Line2());

        orbit::Line1 *line1 = ps_tle->mutable_line1();
        line1->set_satellite_number(tle.NoradNumber());
        line1->set_classification(to_Classification(
            tle.Line1()[TLE1_COL_NORADNUM + TLE1_LEN_NORADNUM]));
        line1->set_launch_year(
            std::stoi(tle.IntDesignator().substr(0, TLE1_LEN_INTLDESC_A)));
        line1->set_launch_number(std::stoi(tle.IntDesignator().substr(
            TLE1_LEN_INTLDESC_A, TLE1_LEN_INTLDESC_A + TLE1_LEN_INTLDESC_B)));
        line1->set_launch_piece(tle.IntDesignator().substr(
            TLE1_LEN_INTLDESC_A + TLE1_LEN_INTLDESC_B, TLE1_LEN_INTLDESC_C));
        line1->set_raw_epoch(std::stod(tle.Line1().substr(
            TLE1_COL_EPOCH_A, TLE1_LEN_EPOCH_A + TLE1_LEN_EPOCH_B)));
        line1->set_epoch(utils::to_unix_timestamp(tle.Epoch()));
        line1->set_first_derivative_mean_motion(tle.MeanMotionDt2());
        line1->set_second_derivative_mean_motion(tle.MeanMotionDdt6());
        line1->set_bstar(tle.BStar());
        line1->set_ephemeris_type(std::atoi(&tle.Line1()[TLE1_COL_EPHEMTYPE]));
        line1->set_element_set_number(
            std::stoi(tle.Line1().substr(TLE1_COL_ELNUM, TLE1_LEN_ELNUM)));

        orbit::Line2 *line2 = ps_tle->mutable_line2();
        line2->set_satellite_number(tle.NoradNumber());
        line2->set_inclination(tle.Inclination(true));
        line2->set_right_ascension(tle.RightAscendingNode(true));
        line2->set_eccentricity(tle.Eccentricity());
        line2->set_argument_of_perigee(tle.ArgumentPerigee(true));
        line2->set_mean_anomaly(tle.MeanAnomaly(true));
        line2->set_mean_motion(tle.MeanMotion());
        line2->set_revolution_number(tle.OrbitNumber());

        orbit::OrbitElements *oe = ps_tle->mutable_orbit_elements();
        oe->set_semi_major_axis_km(0.0);
        oe->set_eccentricity(tle.Eccentricity());
        oe->set_inclination_deg(tle.Inclination(true));
        oe->set_raan_deg(tle.RightAscendingNode(true));
        oe->set_argument_of_perigee_deg(tle.ArgumentPerigee(true));
        oe->set_true_anomaly_deg(tle.MeanAnomaly(true));

        libsgp4::DateTime epoch = tle.Epoch();

        ps_tle->mutable_epoch()->set_seconds(utils::to_unix_timestamp(epoch));

        // std::cout << "Epoch = " << tle.Epoch() << '\n';
        // std::cout << "Epoch Ticks = " << tle.Epoch().Ticks() << '\n';
        std::cout << tle.ToString() << '\n';

        // radians per minutes
        // the mean motion (revolutions per day)
        std::cout << "Mean Motion: " << tle.MeanMotion() << '\n';
        std::cout << "Orbital Period(in minutes): " << 1440 / tle.MeanMotion()
                  << '\n';

        libsgp4::SGP4 sat(tle);
        {
            // At TLE Epoch
            const libsgp4::Eci eci_epoch = sat.FindPosition(epoch);

            orbit::Propagation *at_tle_epoch_prop =
                reply->mutable_at_tle_epoch();

            // --- ECI state vector ---
            fill_StateVector(eci_epoch, at_tle_epoch_prop->mutable_state());

            // --- Geodetic position ---
            fill_GeodeticPosition(eci_epoch,
                                  at_tle_epoch_prop->mutable_geodetic());

            // --- Metadata ---
            at_tle_epoch_prop->mutable_epoch()->set_seconds(
                utils::to_unix_timestamp(epoch));
            at_tle_epoch_prop->set_propagator(orbit::PROPAGATOR_TYPE_SGP4);
        }

        libsgp4::DateTime now = libsgp4::DateTime::Now(true);
        {
            // At Now
            const libsgp4::Eci now_epoch = sat.FindPosition(now);

            orbit::Propagation *at_now_utc_prop = reply->mutable_at_now_utc();

            // --- ECI state vector ---
            fill_StateVector(now_epoch, at_now_utc_prop->mutable_state());

            // --- Geodetic position ---
            fill_GeodeticPosition(now_epoch,
                                  at_now_utc_prop->mutable_geodetic());

            // --- Metadata ---
            at_now_utc_prop->mutable_epoch()->set_seconds(
                utils::to_unix_timestamp(epoch));
            at_now_utc_prop->set_propagator(orbit::PROPAGATOR_TYPE_SGP4);
        }
        // std::cout << "Now = " << now.ToString() << '\n';
        // std::cout << "Now Ticks = " << now.Ticks() << '\n';
        reply->mutable_tle_age()->set_seconds(utils::to_unix_timestamp(now) -
                                              utils::to_unix_timestamp(epoch));
        // 24*60
        int orbital_period = 1440 / tle.MeanMotion();

        for (int tick = std::floor(-0.2 * orbital_period);
             tick <= std::ceil(0.8 * orbital_period); ++tick) {

            libsgp4::DateTime nowtick = now.AddMinutes(tick);
            // std::cout << nowtick.ToString() << '\n';
            // std::cout << "Now + 10mins = " << now.ToString() << '\n';
            // std::cout << "Now Ticks + 10mins = " << now.Ticks() << '\n';
            {
                // At Now
                const libsgp4::Eci nowtick_epoch = sat.FindPosition(nowtick);

                orbit::Propagation *at_nowtick_utc_prop =
                    reply->add_propagations();

                // --- ECI state vector ---
                fill_StateVector(nowtick_epoch,
                                 at_nowtick_utc_prop->mutable_state());

                // --- Geodetic position ---
                fill_GeodeticPosition(nowtick_epoch,
                                      at_nowtick_utc_prop->mutable_geodetic());

                // --- Metadata ---
                // now_unix + tick * 60
                at_nowtick_utc_prop->mutable_epoch()->set_seconds(
                    utils::to_unix_timestamp(nowtick));
                at_nowtick_utc_prop->set_propagator(
                    orbit::PROPAGATOR_TYPE_SGP4);
            }
        }
    }
}
