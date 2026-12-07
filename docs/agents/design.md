# Design

What a class, an interface or a refactor is held to before it is proposed.

## One responsibility

A class has one responsibility, said in one sentence without an "and".
Removing a class is not worth giving another a second responsibility.

When the getters of a value type all take the same index, the index names an
entity. The entity gets a type of its own, unless an abstraction that exists
already holds the concept.

## Capabilities and contracts

When a feature needs what an existing class almost does, the capability
joins the contract of that class. What is new stays a thin adaptor over it,
and no sibling repeats its machinery.

An interface is right for any implementation and any caller, not only for
those that exist. An object kept beyond the call is taken as a
`std::shared_ptr`; a const reference is for what nothing outlives the call
with. A sentence asking the caller to keep an object alive does not stand
in for a type that guarantees it. How a class provides its instance is its
own business and shapes no interface.

Interfaces are pure. None has a public method over private `do_` hooks. A
rule every implementation must follow lives in a concrete class that
callers go through, or in a small interface of its own.

## Open to extension

What varies between the users of an abstraction goes into open types, one
per family of users. No single parameter type is sized to the users of
today. An implementation works for everything its interface accepts and
never casts an argument down to the one kind it knows.

The hardware layer has its own form of this rule, in
[plugins](plugins.md#the-backend-surface).

## General solutions

A problem gets its general solution, not a workaround and not a switch for
one case. This holds for performance too: a general reformulation comes
before a special path.

Code is shared when sharing adds less than it removes. A prototype object, a
second representation of the same fact or a callback helper costs more than
the few lines it saves. When several helpers each carry part of one rule,
the rule gets a value type.

Nothing arrives ahead of its first user: a method of a contract, a helper
or a mock comes with the code that needs it.

## Misuse

A limit whose violation would crash or corrupt is designed away, slowly if
need be. The supported concurrent use is always safe. A use that is not
supported may be a documented precondition with a warning, when protecting
it would cost visible machinery.
