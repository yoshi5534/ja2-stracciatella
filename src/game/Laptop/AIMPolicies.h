#ifndef __AIMPOLICIES_H
#define __AIMPOLICIES_H

#include <string_theory/string>

#include <vector>

void EnterAimPolicies(void);
void ExitAimPolicies(void);
void HandleAimPolicies(void);
void RenderAimPolicies(void);
void EnterInitAimPolicies(void);

// The titles of the sections of the policies, as the table of contents shows them
std::vector<ST::string> GetAimPolicyTitles();

#endif
