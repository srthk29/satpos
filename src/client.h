#ifndef CLIENT_SRC_H
#define CLIENT_SRC_H
#include "Tle.h"
#include "api/v5/sat.pb.h"
#include <string>

namespace orbit = api::v5;

std::string get_tle(int catnr);
void propagate(const libsgp4::Tle& tle, orbit::GetPropagationResponse* reply);
void parse_and_propagate(const std::string &body, orbit::GetPropagationResponse *reply);
#endif
