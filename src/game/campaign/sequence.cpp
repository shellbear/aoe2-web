// sequence.cpp: Sequence (sequence.h). Partly reconstructed: only the
// registration with the reflection, which Engine::createTypes calls
// fifteenth, the instances of the reflection's templates it makes, and the
// reader of a ref_ptr<SequenceItem> from JSON (0x55daf0,
// engine/serialize/serializers/refptrserializer.h), which reading the new
// DLC campaigns' sequences reaches.
//
// Original path: not known (provisional). The unit's bounds are not settled:
// it ends at 0x55e8a0 (SequenceItem's file follows) and holds from about
// 0x55c610 the instances for the member, not reconstructed yet:
//   0x55c610, 0x55c6d0   the checked read and write of a ref_ptr<SequenceItem>
//                        through a Stream (SRead<T> and SWrite<T>, as
//                        engine/strings/strings.cpp's for int), which call
//                        the next two
//   0x55cae0             the read of a ref_ptr<SequenceItem> from a Stream:
//                        the hash of its class's name ("& typeHash"), 0 for
//                        null; the type of that hash ("Type %s is not known
//                        to reflect system" with T's name if there is none)
//                        makes the object (slot 9), which `value` takes
//                        before the type reads it (slot 3)
//   0x55d080             its write: 0 for null, else the hash of the name of
//                        T's own registered type ("pType->getName(
//                        ).GetHash( )"), then that type writes the object
//                        (slot 5)
//   0x55ca10             the description of an object of T by its
//                        registered type (slot 6; "No Binary (dump)
//                        serializer registed for type: %s" when there is
//                        none), which 0x55d5f0 calls
//   0x55cd50, 0x55d2b0   the read and write of a vector of them through a
//                        Stream ("& numElements", "Too many vector
//                        elements!"; "a[ i ]")
//   0x55d5f0, 0x55d710   the descriptions of a ref_ptr ("ref_ptr:",
//                        "nullptr") and of the vector ("%d items.")
//   0x55df60             the reader of the vector from JSON
//                        (engine/serialize/serializers/stdserializer.h's),
//                        which calls 0x55daf0
//   0x55e480             Serializer<ref_ptr<SequenceItem> >::write, a failure
//                        "Serializer< ref_ptr< T > >::write not implemented"
//   0x55e4f0             the writer of the vector to JSON (stdserializer.h)
//   0x55d590, 0x55d900, 0x55da00, 0x55da10, 0x55da80, 0x55e3a0, 0x55e410
//                        the member's describe, describeValue, getTypeInfo,
//                        reads (JSON, Stream) and writes (JSON, Stream)
// The names of 0x55ca10 to 0x55d2b0 sort between addMember's and create's;
// what they are called is not known.

#include "game/campaign/sequence.h"

#include "engine/reflect/reflect.h"
#include "engine/serialize/serializers/refptrserializer.h"

// 0x55c8c0
template
void ReflectClass<Sequence>::addMember<std::vector<ref_ptr<SequenceItem> > >(String name,
    void (Sequence::*set)(const std::vector<ref_ptr<SequenceItem> > &),
    std::vector<ref_ptr<SequenceItem> > &(Sequence::*get)(),
    const std::vector<ref_ptr<SequenceItem> > &(Sequence::*getConst)() const);

// 0x55d520
template
void *ReflectClass<Sequence>::create();

// 0x55daf0
// Same 0.98: the success's constructor (refptrserializer.h).
template
Result Serializer<ref_ptr<SequenceItem> >::read(const OmJson &, ref_ptr<SequenceItem> &);

// 0x55e1d0
void registerSequence()
{
    g_reflectRegistry->add(new ReflectClass<Sequence>("Sequence"));
    reflectMember("Sequence", "SequenceItems", &Sequence::setSequenceItems, &Sequence::getSequenceItems,
                  &Sequence::getSequenceItems);
}
