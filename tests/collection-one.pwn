#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI\test>
#include <SSI\collection>
#include <SSI\dictionary>

static
    Collection:Single<1>,
    Collection<Generation>:Aged<1>,
    Collection:Row[3]<1>,
    Collection:Shared<1, 1>,
    Collection:Tagged[2]<Lone:1>,
    Collection:OneRow[1]<3>,
    Collection:Faction[Clan:1]<2>
;

static
    Dictionary:Number<1>,
    Dictionary:Word<1, 8>
;

main() {
}

test PlainCollectionOfOne() {
    ASSERT_EQ(Collection_Alloc(Single), Single:0);
    ASSERT_EQ(Collection_Alloc(Single), Single:-1);
    ASSERT_EQ(Collection_Count(Single), 1);
    ASSERT(Collection_Remove(Single, Single:0));
    ASSERT_FALSE(Collection_Contains(Single, Single:0));
    ASSERT_EQ(Collection_Alloc(Single), Single:0);
    ASSERT(Collection_Clear(Single));
    ASSERT_EQ(Collection_Count(Single), 0);
    ASSERT_EQ(Collection_Alloc(Single), Single:0);
}

test GenerationCollectionOfOne() {
    new const
        Aged:id = Collection_Alloc(Aged),
        generation = Collection_Generation(Aged, id)
    ;

    ASSERT_EQ(id, Aged:0);
    ASSERT(Collection_Remove(Aged, id));
    ASSERT_EQ(Collection_Generation(Aged, id), -1);
    ASSERT_EQ(Collection_Alloc(Aged), Aged:0);
    ASSERT_EQ(Collection_Generation(Aged, id), (generation + 1) & cellmax);
    ASSERT_FALSE(Collection_Alive(Aged, id, generation));
}

test IndexedCollectionOfOne() {
    ASSERT_EQ(Collection_Alloc(Row[1]), Row:0);
    ASSERT_EQ(Collection_Alloc(Row[1]), Row:-1);
    ASSERT_EQ(Collection_Alloc(Row[2]), Row:0);
    ASSERT(Collection_Contains(Row[1], Row:0));
    ASSERT_FALSE(Collection_Contains(Row[0], Row:0));
    ASSERT(Collection_Remove(Row[1], Row:0));
    ASSERT_FALSE(Collection_Contains(Row[1], Row:0));

    new
        walked
    ;

    foreach (new Row:id : Row[2]) {
        walked += 1;
        ASSERT_EQ(id, Row:0);
    }

    ASSERT_EQ(walked, 1);
}

test TaggedIndexedCollectionOfOne() {
    ASSERT_EQ(Collection_Alloc(Tagged[0]), Tagged:0);
    ASSERT_EQ(Collection_Alloc(Tagged[0]), Tagged:-1);
    ASSERT(Collection_Clear(Tagged[0]));
    ASSERT_EQ(Collection_Alloc(Tagged[0]), Tagged:0);
}

test IndexedCollectionOfOneRow() {
    ASSERT_EQ(Collection_Alloc(OneRow[0]), OneRow:0);
    ASSERT_EQ(Collection_Alloc(OneRow[0]), OneRow:1);
    new
        index = 1
    ;

    ASSERT_EQ(Collection_Alloc(OneRow[index]), OneRow:-1);
    ASSERT_EQ(Collection_Count(OneRow[0]), 2);
    ASSERT_EQ(Collection_Alloc(Faction[Clan:0]), Faction:0);
    ASSERT_EQ(Collection_Count(Faction[Clan:0]), 1);
}

test GroupCollectionOfOne() {
    ASSERT(Collection_Add(Shared<0>, 0));
    ASSERT_FALSE(Collection_Add(Shared<0>, 0));
    ASSERT(Collection_Contains(Shared<0>, 0));
    ASSERT_EQ(Collection_Count(Shared<0>), 1);
    ASSERT(Collection_Remove(Shared<>, 0));
    ASSERT_EQ(Collection_Count(Shared<0>), 0);
}

test DictionariesOfOne() {
    new
        value
    ;

    ASSERT(Dictionary_Set(Number, 42, 7));
    ASSERT(Dictionary_Get(Number, 42, value));
    ASSERT_EQ(value, 7);
    ASSERT_FALSE(Dictionary_Set(Number, 43, 8));
    ASSERT(Dictionary_Remove(Number, 42));

    ASSERT(Dictionary_Set(Word<>, "one", 1));
    ASSERT(Dictionary_Get(Word<>, "one", value));
    ASSERT_EQ(value, 1);
    ASSERT_FALSE(Dictionary_Set(Word<>, "two", 2));
    ASSERT(Dictionary_Remove(Word<>, "one"));
    ASSERT(Dictionary_Set(Word<>, "two", 2));
}
