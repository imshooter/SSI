#define SSI_TESTS
#define SSI_TEST_EXIT

#include <open.mp>
#include <SSI_Extra\async-bcrypt>
#include <SSI\test>

/**
 * Needs the samp-bcrypt plugin.
 */

test HashesAndChecks() {
    new
        hash[BCRYPT_HASH_LENGTH]
    ;

    Test_Async(5000);

    new const
        first = await_str(hash) BCrypt_HashAsync("secret", 4)
    ;

    ASSERT_EQ(first, '$');
    ASSERT_EQ(strlen(hash), 60);

    new const
        right = await BCrypt_CheckAsync("secret", hash),
        wrong = await BCrypt_CheckAsync("nope", hash)
    ;

    ASSERT_EQ(right, 1);
    ASSERT_EQ(wrong, 0);
    Test_Done();
}

bool:IsRefused(const hash[], at = 0, character = 0) {
    new
        broken[BCRYPT_HASH_LENGTH]
    ;

    strcat(broken, hash);

    if (character != 0) {
        broken[at] = character;
    }

    new const
        AsyncTask:asyncTask = BCrypt_CheckAsync("secret", broken)
    ;

    return AsyncTask_IsDone(asyncTask) && AsyncTask_Result(asyncTask) == 0;
}

test BrokenHashesAnswerAtOnce() {
    new const
        hash[] = "$2b$04$9s2DAkI9M2dJy0n9lWG.VeddOLiZeeEWtrEO7L.EW7ACJSP.MuS6q"
    ;

    ASSERT(IsRefused(""));
    ASSERT(IsRefused("not a hash"));
    ASSERT(IsRefused(hash, 2, 'z'));
    ASSERT(IsRefused(hash, 3, 'z'));
    ASSERT(IsRefused(hash, 4, 'A'));
    ASSERT(IsRefused(hash, 28, 'A'));
    ASSERT(IsRefused(hash, 40, '!'));
    ASSERT(IsRefused(hash, 59, 'z'));
    ASSERT_FALSE(IsRefused(hash));
}

test CostsOutOfRangeAnswerAtOnce() {
    ASSERT(AsyncTask_IsDone(BCrypt_HashAsync("secret", 3)));
    ASSERT(AsyncTask_IsDone(BCrypt_HashAsync("secret", 32)));
}

test EveryHashIsRead() {
    new
        hash[BCRYPT_HASH_LENGTH]
    ;

    Test_Async(10000);

    for (new i; i != 100; ++i) {
        await_str(hash) BCrypt_HashAsync("secret", 4);

        new const
            match = await BCrypt_CheckAsync("secret", hash)
        ;

        ASSERT_EQ(match, 1);
    }

    Test_Done();
}

test NothingIsLeft() {
    ASSERT_EQ(AsyncTask_Waiting(), 0);
}

main() {
}
