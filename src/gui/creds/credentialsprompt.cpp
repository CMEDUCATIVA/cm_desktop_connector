/*
 * SPDX-FileCopyrightText: 2026 CM Educativa
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "credentialsprompt.h"

namespace OCC
{

namespace
{
CredentialsPrompt *currentPrompt = nullptr;
}

CredentialsPrompt *CredentialsPrompt::current()
{
    return currentPrompt;
}

void CredentialsPrompt::setCurrent(CredentialsPrompt *prompt)
{
    currentPrompt = prompt;
}

} // namespace OCC
