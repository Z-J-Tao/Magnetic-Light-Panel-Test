/* led.c — ops 表派发 */

#include "led.h"
#include <assert.h>

void led_on(led_t *me)
{
    assert(me != NULL);
    assert(me->ops != NULL);
    assert(me->ops->on != NULL);
    me->state = 1;
    me->ops->on(me);
}

void led_off(led_t *me)
{
    assert(me != NULL);
    assert(me->ops != NULL);
    assert(me->ops->off != NULL);
    me->state = 0;
    me->ops->off(me);
}

void led_set_brightness(led_t *me, int level)
{
    assert(me != NULL);
    assert(me->ops != NULL);
    if (me->ops->set_brightness == NULL) return;

    if (level < 0) level = 0;
    if (level > 100) level = 100;
    me->ops->set_brightness(me, level);
}

void led_toggle(led_t *me)
{
    assert(me != NULL);
    if (me->state)
        led_off(me);
    else
        led_on(me);
}

int led_get_state(led_t *me)
{
    assert(me != NULL);
    return me->state;
}

void led_deinit(led_t *me)
{
    assert(me != NULL);
    assert(me->ops != NULL);
    assert(me->ops->deinit != NULL);
    me->ops->deinit(me);
}
