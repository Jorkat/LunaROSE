#pragma once
namespace LunaCraftFeedback
{
    // Play the original SE_SuccessMake / SE_FailMake Lua effect locally.
    // The network echo path still plays it for other player characters.
    void PlayLocalResult(int clientIndex,bool success);
}
